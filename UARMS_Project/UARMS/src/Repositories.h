#pragma once
// ============================================================================
// Repositories.h  -  database persistence for the Person hierarchy (CRUD).
// Person + subtype rows + login account are written in ONE transaction.
// ============================================================================
#include "Ui.h"
#include "Models.h"

namespace UARMS {

    /// Creates / resets login accounts.
    public ref class AccountService abstract sealed {
    public:
        static String^ NewTempPassword() {
            Random^ r = gcnew Random();
            return "Uni@" + Convert::ToString(r->Next(100000, 999999));
        }

        /// Adds a users row inside an open transaction; returns the temporary password.
        static String^ CreateAccount(DbTransaction^ tx, int personId, RoleType role) {
            String^ pwd = NewTempPassword();
            String^ salt = PasswordHasher::NewSalt();
            tx->Exec("INSERT INTO users(PersonID, PasswordHash, Salt, Role) VALUES (@p0, @p1, @p2, @p3)",
                gcnew array<Object^>{ personId, PasswordHasher::Hash(salt, pwd), salt, (int)role });
            return pwd;
        }

        static String^ ResetPassword(int userId) {
            String^ pwd = NewTempPassword();
            String^ salt = PasswordHasher::NewSalt();
            Db::Exec("UPDATE users SET PasswordHash=@p0, Salt=@p1, FailedAttempts=0 WHERE UserID=@p2",
                gcnew array<Object^>{ PasswordHasher::Hash(salt, pwd), salt, userId });
            return pwd;
        }
    };

    /// Operations shared by every Person subtype.
    public ref class PersonDao abstract sealed {
    public:
        literal String^ Cols =
            "p.PersonID, p.FirstName, p.LastName, p.OtherNames, p.Gender, p.DateOfBirth, "
            "p.Nationality, p.Email, p.Phone, p.Address";

        static int Insert(DbTransaction^ tx, Person^ p) {
            long long id = tx->Exec(
                "INSERT INTO person(PersonType, FirstName, LastName, OtherNames, Gender, DateOfBirth, "
                "Nationality, Email, Phone, Address) VALUES (@p0,@p1,@p2,@p3,@p4,@p5,@p6,@p7,@p8,@p9)",
                gcnew array<Object^>{ p->GetRoleName(), p->FirstName, p->LastName, p->OtherNames, p->Gender,
                    p->DateOfBirth, p->Nationality, p->Email, p->Phone, p->Address });
            return (int)id;
        }

        static void Update(DbTransaction^ tx, Person^ p) {
            tx->Exec(
                "UPDATE person SET FirstName=@p0, LastName=@p1, OtherNames=@p2, Gender=@p3, DateOfBirth=@p4, "
                "Nationality=@p5, Email=@p6, Phone=@p7, Address=@p8 WHERE PersonID=@p9",
                gcnew array<Object^>{ p->FirstName, p->LastName, p->OtherNames, p->Gender, p->DateOfBirth,
                    p->Nationality, p->Email, p->Phone, p->Address, p->Id });
        }

        static void Fill(Person^ p, DataRow^ r) {
            p->Id = Convert::ToInt32(r["PersonID"]);
            p->FirstName = Ui::Str(r["FirstName"]);
            p->LastName = Ui::Str(r["LastName"]);
            p->OtherNames = Ui::Str(r["OtherNames"]);
            p->Gender = Ui::Str(r["Gender"]);
            p->DateOfBirth = Convert::ToDateTime(r["DateOfBirth"]);
            p->Nationality = Ui::Str(r["Nationality"]);
            p->Email = Ui::Str(r["Email"]);
            p->Phone = Ui::Str(r["Phone"]);
            p->Address = Ui::Str(r["Address"]);
        }

        /// Deleting the person cascades to the subtype row and login account.
        /// It is blocked by the database when grades, registrations or fees exist.
        static void Delete(int personId) {
            Db::Exec("DELETE FROM person WHERE PersonID = @p0", gcnew array<Object^>{ personId });
        }
    };

    public ref class StudentRepository abstract sealed {
    public:
        static DataTable^ Search(String^ s) {
            return Db::Query(
                "SELECT p.PersonID AS Id, st.StudentNumber, CONCAT(p.FirstName,' ',p.LastName) AS Name, p.Email, "
                "pr.Name AS Programme, st.CurrentLevel, st.Status "
                "FROM student st JOIN person p ON p.PersonID = st.PersonID "
                "JOIN programme pr ON pr.ProgrammeID = st.ProgrammeID "
                "WHERE p.FirstName LIKE @p0 OR p.LastName LIKE @p0 OR st.StudentNumber LIKE @p0 OR p.Email LIKE @p0 "
                "ORDER BY p.LastName, p.FirstName LIMIT 500",
                gcnew array<Object^>{ "%" + s + "%" });
        }

        static Student^ GetById(int id) {
            DataTable^ dt = Db::Query(
                "SELECT " + PersonDao::Cols + ", st.StudentNumber, st.ProgrammeID, st.EntryYear, st.CurrentLevel, "
                "st.Status, st.GuardianName, st.GuardianPhone, st.PreviousSchool "
                "FROM person p JOIN student st ON st.PersonID = p.PersonID WHERE p.PersonID = @p0",
                gcnew array<Object^>{ id });
            if (dt->Rows->Count == 0) return nullptr;
            DataRow^ r = Db::Row(dt, 0);
            Student^ s = gcnew Student();
            PersonDao::Fill(s, r);
            s->StudentNumber = Ui::Str(r["StudentNumber"]);
            s->ProgrammeId = Convert::ToInt32(r["ProgrammeID"]);
            s->EntryYear = Convert::ToInt32(r["EntryYear"]);
            s->CurrentLevel = Convert::ToInt32(r["CurrentLevel"]);
            s->Status = Ui::Str(r["Status"]);
            s->GuardianName = Ui::Str(r["GuardianName"]);
            s->GuardianPhone = Ui::Str(r["GuardianPhone"]);
            s->PreviousSchool = Ui::Str(r["PreviousSchool"]);
            return s;
        }

        /// Returns the temporary password of the new account. s->StudentNumber / s->Id are filled in.
        static String^ Insert(Student^ s) {
            DbTransaction^ tx = gcnew DbTransaction();
            try {
                int id = PersonDao::Insert(tx, s);
                s->Id = id;
                s->StudentNumber = String::Format("{0}{1:D5}", s->EntryYear, id);
                tx->Exec("INSERT INTO student(PersonID, StudentNumber, ProgrammeID, EntryYear, CurrentLevel, Status, "
                         "GuardianName, GuardianPhone, PreviousSchool) VALUES (@p0,@p1,@p2,@p3,@p4,@p5,@p6,@p7,@p8)",
                    gcnew array<Object^>{ id, s->StudentNumber, s->ProgrammeId, s->EntryYear, s->CurrentLevel,
                        s->Status, s->GuardianName, s->GuardianPhone, s->PreviousSchool });
                String^ pwd = AccountService::CreateAccount(tx, id, RoleType::Student);
                tx->Commit();
                return pwd;
            }
            catch (Exception^) { tx->Rollback(); throw; }
        }

        static void Update(Student^ s) {
            DbTransaction^ tx = gcnew DbTransaction();
            try {
                PersonDao::Update(tx, s);
                tx->Exec("UPDATE student SET ProgrammeID=@p0, EntryYear=@p1, CurrentLevel=@p2, Status=@p3, "
                         "GuardianName=@p4, GuardianPhone=@p5, PreviousSchool=@p6 WHERE PersonID=@p7",
                    gcnew array<Object^>{ s->ProgrammeId, s->EntryYear, s->CurrentLevel, s->Status,
                        s->GuardianName, s->GuardianPhone, s->PreviousSchool, s->Id });
                tx->Commit();
            }
            catch (Exception^) { tx->Rollback(); throw; }
        }
    };

    public ref class FacultyRepository abstract sealed {
    public:
        static DataTable^ Search(String^ s) {
            return Db::Query(
                "SELECT p.PersonID AS Id, f.StaffNumber, CONCAT(p.FirstName,' ',p.LastName) AS Name, p.Email, "
                "d.Name AS Department, f.AcademicRank "
                "FROM faculty f JOIN person p ON p.PersonID = f.PersonID "
                "JOIN department d ON d.DepartmentID = f.DepartmentID "
                "WHERE p.FirstName LIKE @p0 OR p.LastName LIKE @p0 OR f.StaffNumber LIKE @p0 OR p.Email LIKE @p0 "
                "ORDER BY p.LastName, p.FirstName LIMIT 500",
                gcnew array<Object^>{ "%" + s + "%" });
        }

        static Faculty^ GetById(int id) {
            DataTable^ dt = Db::Query(
                "SELECT " + PersonDao::Cols + ", f.StaffNumber, f.DepartmentID, f.AcademicRank, f.Qualification, "
                "f.Specialization, f.HireDate FROM person p JOIN faculty f ON f.PersonID = p.PersonID "
                "WHERE p.PersonID = @p0", gcnew array<Object^>{ id });
            if (dt->Rows->Count == 0) return nullptr;
            DataRow^ r = Db::Row(dt, 0);
            Faculty^ f = gcnew Faculty();
            PersonDao::Fill(f, r);
            f->StaffNumber = Ui::Str(r["StaffNumber"]);
            f->DepartmentId = Convert::ToInt32(r["DepartmentID"]);
            f->AcademicRank = Ui::Str(r["AcademicRank"]);
            f->Qualification = Ui::Str(r["Qualification"]);
            f->Specialization = Ui::Str(r["Specialization"]);
            f->HireDate = Convert::ToDateTime(r["HireDate"]);
            return f;
        }

        static String^ Insert(Faculty^ f) {
            DbTransaction^ tx = gcnew DbTransaction();
            try {
                int id = PersonDao::Insert(tx, f);
                f->Id = id;
                f->StaffNumber = String::Format("FAC{0:D4}", id);
                tx->Exec("INSERT INTO faculty(PersonID, StaffNumber, DepartmentID, AcademicRank, Qualification, "
                         "Specialization, HireDate) VALUES (@p0,@p1,@p2,@p3,@p4,@p5,@p6)",
                    gcnew array<Object^>{ id, f->StaffNumber, f->DepartmentId, f->AcademicRank, f->Qualification,
                        f->Specialization, f->HireDate });
                String^ pwd = AccountService::CreateAccount(tx, id, RoleType::Faculty);
                tx->Commit();
                return pwd;
            }
            catch (Exception^) { tx->Rollback(); throw; }
        }

        static void Update(Faculty^ f) {
            DbTransaction^ tx = gcnew DbTransaction();
            try {
                PersonDao::Update(tx, f);
                tx->Exec("UPDATE faculty SET DepartmentID=@p0, AcademicRank=@p1, Qualification=@p2, "
                         "Specialization=@p3, HireDate=@p4 WHERE PersonID=@p5",
                    gcnew array<Object^>{ f->DepartmentId, f->AcademicRank, f->Qualification,
                        f->Specialization, f->HireDate, f->Id });
                tx->Commit();
            }
            catch (Exception^) { tx->Rollback(); throw; }
        }
    };

    public ref class AdminRepository abstract sealed {
    public:
        static DataTable^ Search(String^ s) {
            return Db::Query(
                "SELECT p.PersonID AS Id, a.StaffNumber, CONCAT(p.FirstName,' ',p.LastName) AS Name, p.Email, "
                "a.Position, a.Office "
                "FROM admin_staff a JOIN person p ON p.PersonID = a.PersonID "
                "WHERE p.FirstName LIKE @p0 OR p.LastName LIKE @p0 OR a.StaffNumber LIKE @p0 OR a.Position LIKE @p0 "
                "ORDER BY p.LastName, p.FirstName LIMIT 500",
                gcnew array<Object^>{ "%" + s + "%" });
        }

        static AdminStaff^ GetById(int id) {
            DataTable^ dt = Db::Query(
                "SELECT " + PersonDao::Cols + ", a.StaffNumber, a.Position, a.Office "
                "FROM person p JOIN admin_staff a ON a.PersonID = p.PersonID WHERE p.PersonID = @p0",
                gcnew array<Object^>{ id });
            if (dt->Rows->Count == 0) return nullptr;
            DataRow^ r = Db::Row(dt, 0);
            AdminStaff^ a = gcnew AdminStaff();
            PersonDao::Fill(a, r);
            a->StaffNumber = Ui::Str(r["StaffNumber"]);
            a->Position = Ui::Str(r["Position"]);
            a->Office = Ui::Str(r["Office"]);
            return a;
        }

        static String^ Insert(AdminStaff^ a) {
            DbTransaction^ tx = gcnew DbTransaction();
            try {
                int id = PersonDao::Insert(tx, a);
                a->Id = id;
                a->StaffNumber = String::Format("ADM{0:D4}", id);
                tx->Exec("INSERT INTO admin_staff(PersonID, StaffNumber, Position, Office) VALUES (@p0,@p1,@p2,@p3)",
                    gcnew array<Object^>{ id, a->StaffNumber, a->Position, a->Office });
                String^ pwd = AccountService::CreateAccount(tx, id, RoleType::Admin);
                tx->Commit();
                return pwd;
            }
            catch (Exception^) { tx->Rollback(); throw; }
        }

        static void Update(AdminStaff^ a) {
            DbTransaction^ tx = gcnew DbTransaction();
            try {
                PersonDao::Update(tx, a);
                tx->Exec("UPDATE admin_staff SET Position=@p0, Office=@p1 WHERE PersonID=@p2",
                    gcnew array<Object^>{ a->Position, a->Office, a->Id });
                tx->Commit();
            }
            catch (Exception^) { tx->Rollback(); throw; }
        }
    };
}
