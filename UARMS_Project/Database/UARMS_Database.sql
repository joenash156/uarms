-- ============================================================================
-- UARMS : University Academic Record Management System
-- MySQL 5.7+/8.x or MariaDB 10.4+ (XAMPP)   |   Run as root (password 1234)
-- Re-runnable: drops and recreates the `uarms` database.
-- ============================================================================
DROP DATABASE IF EXISTS uarms;
CREATE DATABASE uarms CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;
USE uarms;

-- ----------------------------------------------------------------------------
-- Reference data
-- ----------------------------------------------------------------------------
CREATE TABLE department (
    DepartmentID INT AUTO_INCREMENT PRIMARY KEY,
    Name         VARCHAR(200) NOT NULL UNIQUE
) ENGINE=InnoDB;

CREATE TABLE programme (
    ProgrammeID     INT AUTO_INCREMENT PRIMARY KEY,
    DepartmentID    INT NOT NULL,
    Name            VARCHAR(200) NOT NULL,
    ProgrammeType   ENUM('BSc','BA','MSc','MA','PhD') NOT NULL,
    CreditsRequired INT NOT NULL DEFAULT 120,
    UNIQUE KEY uq_programme (DepartmentID, Name, ProgrammeType),
    CONSTRAINT fk_programme_dept FOREIGN KEY (DepartmentID)
        REFERENCES department(DepartmentID) ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE=InnoDB;

CREATE TABLE course (
    CourseID    INT AUTO_INCREMENT PRIMARY KEY,
    ProgrammeID INT NOT NULL,
    CourseLevel INT NOT NULL,
    Semester    VARCHAR(100) NOT NULL,
    CourseCode  VARCHAR(50)  NOT NULL,
    CourseTitle VARCHAR(300) NOT NULL,
    Credits     INT NOT NULL,
    UNIQUE KEY uq_course_code (CourseCode),
    KEY idx_course_prog (ProgrammeID, CourseLevel, Semester),
    CONSTRAINT chk_course_level  CHECK (CourseLevel IN (100,200,300,400,500,600,700)),
    CONSTRAINT chk_course_credit CHECK (Credits BETWEEN 1 AND 4),
    CONSTRAINT fk_course_prog FOREIGN KEY (ProgrammeID)
        REFERENCES programme(ProgrammeID) ON DELETE RESTRICT ON UPDATE CASCADE
) ENGINE=InnoDB;

-- Score -> letter grade -> grade point (editable by the registry)
CREATE TABLE grade_scale (
    Letter   VARCHAR(2)   PRIMARY KEY,
    MinScore DECIMAL(5,2) NOT NULL,
    MaxScore DECIMAL(5,2) NOT NULL,
    Points   DECIMAL(3,2) NOT NULL
) ENGINE=InnoDB;

-- ----------------------------------------------------------------------------
-- People (class-table inheritance:  person  <-  student | faculty | admin_staff)
-- ----------------------------------------------------------------------------
CREATE TABLE person (
    PersonID    INT AUTO_INCREMENT PRIMARY KEY,
    PersonType  ENUM('Student','Faculty','Admin') NOT NULL,
    FirstName   VARCHAR(100) NOT NULL,
    LastName    VARCHAR(100) NOT NULL,
    OtherNames  VARCHAR(100) NULL,
    Gender      ENUM('Male','Female','Other') NOT NULL,
    DateOfBirth DATE NOT NULL,
    Nationality VARCHAR(80)  NULL,
    Email       VARCHAR(150) NOT NULL UNIQUE,
    Phone       VARCHAR(30)  NULL,
    Address     VARCHAR(255) NULL,
    CreatedOn   TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    KEY idx_person_name (LastName, FirstName)
) ENGINE=InnoDB;

CREATE TABLE student (
    PersonID       INT PRIMARY KEY,
    StudentNumber  VARCHAR(20) NOT NULL UNIQUE,
    ProgrammeID    INT NOT NULL,
    EntryYear      INT NOT NULL,
    CurrentLevel   INT NOT NULL DEFAULT 100,
    Status         ENUM('Active','Suspended','Deferred','Graduated','Withdrawn') NOT NULL DEFAULT 'Active',
    GuardianName   VARCHAR(150) NULL,
    GuardianPhone  VARCHAR(30)  NULL,
    PreviousSchool VARCHAR(200) NULL,
    KEY idx_student_prog (ProgrammeID),
    CONSTRAINT fk_student_person FOREIGN KEY (PersonID) REFERENCES person(PersonID) ON DELETE CASCADE,
    CONSTRAINT fk_student_prog   FOREIGN KEY (ProgrammeID) REFERENCES programme(ProgrammeID) ON DELETE RESTRICT
) ENGINE=InnoDB;

CREATE TABLE faculty (
    PersonID       INT PRIMARY KEY,
    StaffNumber    VARCHAR(20) NOT NULL UNIQUE,
    DepartmentID   INT NOT NULL,
    AcademicRank   ENUM('Assistant Lecturer','Lecturer','Senior Lecturer','Associate Professor','Professor','Adjunct') NOT NULL,
    Qualification  VARCHAR(200) NULL,
    Specialization VARCHAR(200) NULL,
    HireDate       DATE NOT NULL,
    CONSTRAINT fk_faculty_person FOREIGN KEY (PersonID) REFERENCES person(PersonID) ON DELETE CASCADE,
    CONSTRAINT fk_faculty_dept   FOREIGN KEY (DepartmentID) REFERENCES department(DepartmentID) ON DELETE RESTRICT
) ENGINE=InnoDB;

CREATE TABLE admin_staff (
    PersonID    INT PRIMARY KEY,
    StaffNumber VARCHAR(20) NOT NULL UNIQUE,
    Position    VARCHAR(100) NOT NULL,
    Office      VARCHAR(100) NULL,
    CONSTRAINT fk_admin_person FOREIGN KEY (PersonID) REFERENCES person(PersonID) ON DELETE CASCADE
) ENGINE=InnoDB;

-- Login accounts. Role: 1 = Admin, 2 = Faculty, 3 = Student.
-- PasswordHash = SHA-256( Salt + password ), hex lowercase. Never stored in clear text.
CREATE TABLE users (
    UserID         INT AUTO_INCREMENT PRIMARY KEY,
    PersonID       INT NOT NULL UNIQUE,
    PasswordHash   CHAR(64) NOT NULL,
    Salt           VARCHAR(64) NOT NULL,
    Role           INT NOT NULL,
    IsActive       INT NOT NULL DEFAULT 1,
    FailedAttempts INT NOT NULL DEFAULT 0,
    LastLogin      DATETIME NULL,
    CONSTRAINT fk_users_person FOREIGN KEY (PersonID) REFERENCES person(PersonID) ON DELETE CASCADE
) ENGINE=InnoDB;

-- ----------------------------------------------------------------------------
-- Academic records
-- ----------------------------------------------------------------------------
CREATE TABLE faculty_course (
    AssignmentID INT AUTO_INCREMENT PRIMARY KEY,
    FacultyID    INT NOT NULL,
    CourseID     INT NOT NULL,
    AcademicYear VARCHAR(9)   NOT NULL,
    Semester     VARCHAR(100) NOT NULL,
    UNIQUE KEY uq_assignment (FacultyID, CourseID, AcademicYear, Semester),
    KEY idx_assign_course (CourseID, AcademicYear, Semester),
    CONSTRAINT fk_fc_faculty FOREIGN KEY (FacultyID) REFERENCES faculty(PersonID) ON DELETE CASCADE,
    CONSTRAINT fk_fc_course  FOREIGN KEY (CourseID)  REFERENCES course(CourseID)  ON DELETE RESTRICT
) ENGINE=InnoDB;

-- RESTRICT on both parents: a course (or student) with registrations cannot be deleted.
CREATE TABLE enrollment (
    EnrollmentID INT AUTO_INCREMENT PRIMARY KEY,
    StudentID    INT NOT NULL,
    CourseID     INT NOT NULL,
    AcademicYear VARCHAR(9)   NOT NULL,
    Semester     VARCHAR(100) NOT NULL,
    Status       ENUM('Registered','Completed') NOT NULL DEFAULT 'Registered',
    RegisteredOn TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uq_enrollment (StudentID, CourseID, AcademicYear),
    KEY idx_enroll_course (CourseID, AcademicYear, Semester),
    CONSTRAINT fk_enr_student FOREIGN KEY (StudentID) REFERENCES student(PersonID) ON DELETE RESTRICT,
    CONSTRAINT fk_enr_course  FOREIGN KEY (CourseID)  REFERENCES course(CourseID)  ON DELETE RESTRICT
) ENGINE=InnoDB;

CREATE TABLE grade (
    GradeID      INT AUTO_INCREMENT PRIMARY KEY,
    EnrollmentID INT NOT NULL UNIQUE,
    Score        DECIMAL(5,2) NOT NULL,
    LetterGrade  VARCHAR(2)   NOT NULL,
    GradePoint   DECIMAL(3,2) NOT NULL,
    GradedBy     INT NULL,
    GradedOn     DATETIME DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT chk_score CHECK (Score BETWEEN 0 AND 100),
    CONSTRAINT fk_grade_enr    FOREIGN KEY (EnrollmentID) REFERENCES enrollment(EnrollmentID) ON DELETE RESTRICT,
    CONSTRAINT fk_grade_person FOREIGN KEY (GradedBy) REFERENCES person(PersonID) ON DELETE SET NULL
) ENGINE=InnoDB;

CREATE TABLE fee (
    FeeID        INT AUTO_INCREMENT PRIMARY KEY,
    StudentID    INT NOT NULL,
    AcademicYear VARCHAR(9)   NOT NULL,
    Semester     VARCHAR(100) NOT NULL,
    Description  VARCHAR(200) NOT NULL,
    AmountDue    DECIMAL(10,2) NOT NULL,
    AmountPaid   DECIMAL(10,2) NOT NULL DEFAULT 0,
    DueDate      DATE NOT NULL,
    KEY idx_fee_student (StudentID, AcademicYear),
    CONSTRAINT chk_fee CHECK (AmountDue >= 0 AND AmountPaid >= 0 AND AmountPaid <= AmountDue),
    CONSTRAINT fk_fee_student FOREIGN KEY (StudentID) REFERENCES student(PersonID) ON DELETE RESTRICT
) ENGINE=InnoDB;

CREATE TABLE audit_log (
    LogID     INT AUTO_INCREMENT PRIMARY KEY,
    UserID    INT NULL,
    Action    VARCHAR(60)  NOT NULL,
    Details   VARCHAR(500) NULL,
    CreatedAt TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    KEY idx_audit_time (CreatedAt)
) ENGINE=InnoDB;

-- ----------------------------------------------------------------------------
-- GPA view (used by transcripts and the graduating list)
-- GPA = SUM(GradePoint * Credits) / SUM(Credits) over graded courses.
-- ----------------------------------------------------------------------------
CREATE VIEW v_student_gpa AS
SELECT st.PersonID AS StudentID,
       COALESCE(SUM(c.Credits), 0) AS CreditsAttempted,
       COALESCE(SUM(CASE WHEN g.GradePoint > 0 THEN c.Credits ELSE 0 END), 0) AS CreditsEarned,
       CASE WHEN SUM(c.Credits) IS NULL THEN 0
            ELSE ROUND(SUM(g.GradePoint * c.Credits) / SUM(c.Credits), 2) END AS GPA
FROM student st
LEFT JOIN enrollment e ON e.StudentID = st.PersonID
LEFT JOIN grade g      ON g.EnrollmentID = e.EnrollmentID
LEFT JOIN course c     ON c.CourseID = e.CourseID AND g.GradeID IS NOT NULL
GROUP BY st.PersonID;

-- ============================================================================
-- SEED DATA
-- ============================================================================
INSERT INTO department (DepartmentID, Name) VALUES
 (1,'Computer Science and Information Systems'),
 (2,'Business Administration'),
 (3,'Engineering');

-- NOTE: MSc Information Systems is seeded with 12 required credits so the
-- Graduating List can be demonstrated quickly. Change to a real value for production.
INSERT INTO programme (ProgrammeID, DepartmentID, Name, ProgrammeType, CreditsRequired) VALUES
 (1,1,'Computer Science','BSc',120),
 (2,1,'Information Systems','MSc',12),
 (3,2,'Business Administration','BSc',120);

INSERT INTO grade_scale (Letter, MinScore, MaxScore, Points) VALUES
 ('A',80,100,4.00),('B+',75,79.99,3.50),('B',70,74.99,3.00),('C+',65,69.99,2.50),
 ('C',60,64.99,2.00),('D+',55,59.99,1.50),('D',50,54.99,1.00),('F',0,49.99,0.00);

INSERT INTO course (CourseID, ProgrammeID, CourseLevel, Semester, CourseCode, CourseTitle, Credits) VALUES
 (1,1,100,'Semester 1','CSIS 101','Introduction to Programming',3),
 (2,1,100,'Semester 1','CSIS 102','Discrete Mathematics',3),
 (3,1,200,'Semester 1','CSIS 201','Data Structures',3),
 (4,1,300,'Semester 1','CSIS 313','Intermediate Computer Programming',3),
 (5,2,600,'Semester 1','ISYS 601','Advanced Database Systems',3),
 (6,2,600,'Semester 1','ISYS 602','Systems Analysis and Design',3),
 (7,2,600,'Semester 2','ISYS 603','Information Security',3),
 (8,2,600,'Semester 2','ISYS 604','Research Methods',3),
 (9,3,100,'Semester 1','BUSA 101','Principles of Management',3);

INSERT INTO person (PersonID, PersonType, FirstName, LastName, OtherNames, Gender, DateOfBirth, Nationality, Email, Phone, Address) VALUES
 (1,'Admin',  'Efua',  'Asante',  '', 'Female','1985-04-12','Ghanaian','admin@uarms.edu',         '0200000001','Registry Office'),
 (2,'Faculty','Kwame', 'Mensah',  '', 'Male',  '1979-09-23','Ghanaian','kwame.mensah@uarms.edu',  '0200000002','Faculty Residence'),
 (3,'Student','Ama',   'Owusu',   '', 'Female','2004-02-14','Ghanaian','ama.owusu@uarms.edu',     '0200000003','Berekuso'),
 (4,'Student','Kofi',  'Boateng', '', 'Male',  '1999-11-30','Ghanaian','kofi.boateng@uarms.edu',  '0200000004','Aburi'),
 (5,'Student','Esi',   'Darko',   '', 'Female','1998-06-05','Ghanaian','esi.darko@uarms.edu',     '0200000005','Accra');

INSERT INTO student (PersonID, StudentNumber, ProgrammeID, EntryYear, CurrentLevel, Status, GuardianName, GuardianPhone, PreviousSchool) VALUES
 (3,'202300003',1,2023,300,'Active','Mr. Owusu','0244000003','Achimota School'),
 (4,'202400004',2,2024,600,'Active','Mrs. Boateng','0244000004','KNUST'),
 (5,'202400005',2,2024,600,'Active','Mr. Darko','0244000005','University of Ghana');

INSERT INTO faculty (PersonID, StaffNumber, DepartmentID, AcademicRank, Qualification, Specialization, HireDate) VALUES
 (2,'FAC0002',1,'Senior Lecturer','PhD Computer Science','Databases and Software Engineering','2015-08-01');

INSERT INTO admin_staff (PersonID, StaffNumber, Position, Office) VALUES
 (1,'ADM0001','Registrar','Registry');

-- Demo logins (SHA-256 of salt+password, computed by MySQL):
--   admin@uarms.edu          / Admin@123
--   kwame.mensah@uarms.edu   / Faculty@123
--   ama.owusu@uarms.edu      / Student@123   (also kofi.boateng / esi.darko)
INSERT INTO users (UserID, PersonID, PasswordHash, Salt, Role) VALUES
 (1,1,SHA2(CONCAT('a1f4c2e9b7d03358','Admin@123'),256),  'a1f4c2e9b7d03358',1),
 (2,2,SHA2(CONCAT('7be09d41c6a25f80','Faculty@123'),256),'7be09d41c6a25f80',2),
 (3,3,SHA2(CONCAT('c93e5a7014bd62f1','Student@123'),256),'c93e5a7014bd62f1',3),
 (4,4,SHA2(CONCAT('0d84b6f2a9e1735c','Student@123'),256),'0d84b6f2a9e1735c',3),
 (5,5,SHA2(CONCAT('52f7e1c8d3a0964b','Student@123'),256),'52f7e1c8d3a0964b',3);

INSERT INTO faculty_course (FacultyID, CourseID, AcademicYear, Semester) VALUES
 (2,1,'2025/2026','Semester 1'),(2,5,'2025/2026','Semester 1'),
 (2,6,'2025/2026','Semester 1'),(2,4,'2026/2027','Semester 1');

INSERT INTO enrollment (EnrollmentID, StudentID, CourseID, AcademicYear, Semester, Status) VALUES
 (1,3,1,'2025/2026','Semester 1','Completed'),(2,3,2,'2025/2026','Semester 1','Completed'),
 (3,3,3,'2025/2026','Semester 1','Completed'),
 (4,4,5,'2025/2026','Semester 1','Completed'),(5,4,6,'2025/2026','Semester 1','Completed'),
 (6,4,7,'2025/2026','Semester 2','Completed'),(7,4,8,'2025/2026','Semester 2','Completed'),
 (8,5,5,'2025/2026','Semester 1','Completed'),(9,5,6,'2025/2026','Semester 1','Completed'),
 (10,5,7,'2025/2026','Semester 2','Completed'),(11,5,8,'2025/2026','Semester 2','Completed'),
 (12,3,4,'2026/2027','Semester 1','Registered');

INSERT INTO grade (EnrollmentID, Score, LetterGrade, GradePoint, GradedBy) VALUES
 (1,82,'A',4.00,2),(2,71,'B',3.00,2),(3,65,'C+',2.50,2),
 (4,91,'A',4.00,2),(5,84,'A',4.00,2),(6,88,'A',4.00,2),(7,79,'B+',3.50,2),
 (8,68,'C+',2.50,2),(9,72,'B',3.00,2),(10,61,'C',2.00,2),(11,66,'C+',2.50,2);

INSERT INTO fee (StudentID, AcademicYear, Semester, Description, AmountDue, AmountPaid, DueDate) VALUES
 (3,'2026/2027','Semester 1','Tuition',5000.00,3000.00,'2026-09-30'),
 (3,'2026/2027','Semester 1','Library fee',200.00,200.00,'2026-09-30'),
 (4,'2025/2026','Semester 1','Tuition',6000.00,6000.00,'2025-09-30');

-- ----------------------------------------------------------------------------
-- OPTIONAL hardening (recommended for deployment, not needed for the class demo):
-- the app should not connect as root. Create a least-privilege account instead:
--   CREATE USER 'uarms_app'@'localhost' IDENTIFIED BY 'ChangeMe#2026';
--   GRANT SELECT, INSERT, UPDATE, DELETE ON uarms.* TO 'uarms_app'@'localhost';
-- and change DbUser / DbPassword in src/Core.h.
-- ----------------------------------------------------------------------------
