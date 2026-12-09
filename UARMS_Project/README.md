# UARMS - University Academic Record Management System (C++/CLI, Windows Forms + MySQL)

## 1. Database (XAMPP)
1. Start **MySQL** in XAMPP. The app uses `localhost:3306`, user `root`, password `1234`.
   XAMPP's root password is empty by default. Set it to 1234 in phpMyAdmin (User accounts > root > Change password),
   or in the SQL tab run: `ALTER USER 'root'@'localhost' IDENTIFIED BY '1234';`
   Then set `$cfg['Servers'][$i]['password'] = '1234';` in `C:\xampp\phpMyAdmin\config.inc.php`.
2. phpMyAdmin > **Import** > choose `Database/UARMS_Database.sql` > Go. This creates the `uarms` database, tables, a GPA view and demo data.
   (If you use another password, edit `DbPassword` in `UARMS/src/Core.h`.)

## 2. Visual Studio 2022
Workload needed: **Desktop development with C++** plus **C++/CLI support** (Installer > Individual components > "C++/CLI support for v143 build tools").
1. Connector/NET `MySql.Data` 9.7.0 and its runtime dependencies are bundled in **`UARMS/lib/`**.
2. Open `UARMS.sln`. Choose configuration **Debug | x64** (not ARM64). Build > Rebuild, then F5.
   The post-build step copies the provider and its dependencies beside the .exe.

### References (Solution Explorer > References)
| Reference | Where it comes from |
|---|---|
| System, System.Data, System.Drawing, System.Windows.Forms, System.Xml | .NET Framework 4.7.2 (already in the .vcxproj) |
| **MySql.Data** | `lib\MySql.Data.dll` (Connector/NET 9.7.0; HintPath already set) |

If the references are missing, right-click **References > Add Reference** and add the .NET ones under *Assemblies > Framework*,
and `MySql.Data` via *Browse...* to `lib\MySql.Data.dll`.

### If the .vcxproj does not open
Create it the way you did in class: *CLR Empty Project (.NET Framework)*, then
Linker > System > SubSystem = **Windows**, Linker > Advanced > Entry Point = **main**; add `mainProgram.cpp` and the `src\*.h` files
(Add > Existing Item), add the references above.

## 3. Demo logins
| Role | E-mail | Password |
|---|---|---|
| Admin | admin@uarms.edu | Admin@123 |
| Faculty | kwame.mensah@uarms.edu | Faculty@123 |
| Student | ama.owusu@uarms.edu | Student@123 |
(also kofi.boateng@uarms.edu and esi.darko@uarms.edu, Student@123 - the two MSc students appear on the Graduating List)

## 4. Where each requirement is
| Requirement | Location |
|---|---|
| Inheritance with `Person` base class | `src/Models.h` (Person > Student / Faculty / AdminStaff, interface `IValidatable`, abstract + virtual/override) |
| Abstract UI classes / polymorphism | `src/BaseForms.h` (`CrudForm`, `ReportForm`), `PersonForm` in `frmPeople.h` |
| CRUD on every entity | Students, Faculty, Admin staff, Departments, Programmes, Courses, Course assignment, Fees; Users (activate/reset); Registration (create/delete); Grades (create/update) |
| Reports | Transcript (on screen + printable HTML to save as PDF), Graduating List (name, GPA, class, CSV export) |
| Scalability (10,000+ students) | Indexed FKs and search columns; all grids search server-side with `LIMIT 500`; student look-ups by number instead of huge combo boxes |
| Security | SHA-256 + per-user salt, parameterised SQL (no injection), lock-out after 5 failed logins, role-based menus, faculty can only grade assigned courses (re-checked on save), students only see their own data, audit log |
| User roles | Admin / Faculty / Student (`users.Role`) |
| Data integrity | `ON DELETE RESTRICT` on course/student/programme/department links, UNIQUE keys, CHECK constraints, transactions for multi-table saves |

Graduation rule: credits earned >= programme `CreditsRequired` and GPA >= 2.0.
Classes: First >= 3.6, Second Upper >= 3.0, Second Lower >= 2.5, Third >= 2.0 (edit in `frmReports.h` if your university differs).
Grading scale is in the `grade_scale` table.
