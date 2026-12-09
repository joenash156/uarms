#pragma once
// ============================================================================
// frmSetup.h  -  System setup: Departments, Programmes, Courses, Assignments
// Each class derives from CrudForm and only supplies its fields + SQL.
// ============================================================================
#include "BaseForms.h"

namespace UARMS {

    // ------------------------------------------------------------------ Department
    public ref class frmDepartment : public CrudForm {
    private:
        TextBox^ txtName;
    public:
        frmDepartment(AuthUser^ u) : CrudForm("Departments", "Create and maintain academic departments.", u) { Init(); }
    protected:
        virtual void BuildFields() override { txtName = AddText("Department name"); }

        virtual void ReloadGrid(String^ s) override {
            BindGrid(Db::Query("SELECT DepartmentID AS Id, Name FROM department WHERE Name LIKE @p0 ORDER BY Name",
                gcnew array<Object^>{ "%" + s + "%" }));
        }
        virtual void ClearFields() override { txtName->Clear(); }
        virtual void FillFromRow(DataGridViewRow^ row) override { txtName->Text = Ui::Str(row->Cells["Name"]->Value); }

        virtual bool DoSave() override {
            String^ name = txtName->Text->Trim();
            if (name->Length == 0) { Ui::Warn("Please enter the department name."); return false; }
            Db::Exec("INSERT INTO department(Name) VALUES (@p0)", gcnew array<Object^>{ name });
            Audit::Log(user, "DEPARTMENT_ADD", name);
            Ui::Info("Department saved.");
            return true;
        }
        virtual bool DoUpdate() override {
            String^ name = txtName->Text->Trim();
            if (name->Length == 0) { Ui::Warn("Please enter the department name."); return false; }
            Db::Exec("UPDATE department SET Name=@p0 WHERE DepartmentID=@p1", gcnew array<Object^>{ name, selectedId });
            Audit::Log(user, "DEPARTMENT_UPDATE", name);
            Ui::Info("Department updated.");
            return true;
        }
        virtual bool DoDelete() override {
            Db::Exec("DELETE FROM department WHERE DepartmentID=@p0", gcnew array<Object^>{ selectedId });
            Audit::Log(user, "DEPARTMENT_DELETE", "id " + Convert::ToString(selectedId));
            Ui::Info("Department deleted.");
            return true;
        }
    };

    // ------------------------------------------------------------------ Programme
    public ref class frmProgramme : public CrudForm {
    private:
        ComboBox^ cboDept;
        TextBox^  txtName;
        ComboBox^ cboType;
        TextBox^  txtCredits;
    public:
        frmProgramme(AuthUser^ u) : CrudForm("Academic Programmes", "Programmes offered by each department.", u) { Init(); }
    protected:
        virtual void BuildFields() override {
            cboDept = AddCombo("Department", nullptr);
            Ui::LoadCombo(cboDept, Db::Query("SELECT DepartmentID AS Id, Name FROM department ORDER BY Name"));
            txtName = AddText("Programme name");
            cboType = AddCombo("Programme type", gcnew array<Object^>{ "BSc", "BA", "MSc", "MA", "PhD" });
            txtCredits = AddText("Credits required to graduate");
            txtCredits->Text = "120";
        }

        virtual void ReloadGrid(String^ s) override {
            BindGrid(Db::Query(
                "SELECT p.ProgrammeID AS Id, p.DepartmentID AS _DeptId, d.Name AS Department, p.Name AS Programme, "
                "p.ProgrammeType AS Type, p.CreditsRequired AS Credits "
                "FROM programme p JOIN department d ON d.DepartmentID = p.DepartmentID "
                "WHERE p.Name LIKE @p0 OR d.Name LIKE @p0 ORDER BY d.Name, p.Name",
                gcnew array<Object^>{ "%" + s + "%" }));
        }
        virtual void ClearFields() override {
            cboDept->SelectedIndex = -1; txtName->Clear(); cboType->SelectedIndex = -1; txtCredits->Text = "120";
        }
        virtual void FillFromRow(DataGridViewRow^ row) override {
            Ui::SelectById(cboDept, Convert::ToInt32(row->Cells["_DeptId"]->Value));
            txtName->Text = Ui::Str(row->Cells["Programme"]->Value);
            cboType->SelectedItem = Ui::Str(row->Cells["Type"]->Value);
            txtCredits->Text = Ui::Str(row->Cells["Credits"]->Value);
        }

    private:
        /// Validates the inputs; returns the credits value or -1 when invalid.
        int Check() {
            int credits = 0;
            if (Ui::SelectedId(cboDept) == 0) { Ui::Warn("Select a department."); return -1; }
            if (txtName->Text->Trim()->Length == 0) { Ui::Warn("Enter the programme name."); return -1; }
            if (cboType->SelectedIndex < 0) { Ui::Warn("Select the programme type."); return -1; }
            if (!Int32::TryParse(txtCredits->Text->Trim(), credits) || credits < 1 || credits > 400) {
                Ui::Warn("Credits required must be a number between 1 and 400."); return -1;
            }
            return credits;
        }
    protected:
        virtual bool DoSave() override {
            int credits = Check();
            if (credits < 0) return false;
            Db::Exec("INSERT INTO programme(DepartmentID, Name, ProgrammeType, CreditsRequired) VALUES (@p0,@p1,@p2,@p3)",
                gcnew array<Object^>{ Ui::SelectedId(cboDept), txtName->Text->Trim(), cboType->SelectedItem->ToString(), credits });
            Audit::Log(user, "PROGRAMME_ADD", txtName->Text->Trim());
            Ui::Info("Programme saved.");
            return true;
        }
        virtual bool DoUpdate() override {
            int credits = Check();
            if (credits < 0) return false;
            Db::Exec("UPDATE programme SET DepartmentID=@p0, Name=@p1, ProgrammeType=@p2, CreditsRequired=@p3 WHERE ProgrammeID=@p4",
                gcnew array<Object^>{ Ui::SelectedId(cboDept), txtName->Text->Trim(), cboType->SelectedItem->ToString(), credits, selectedId });
            Audit::Log(user, "PROGRAMME_UPDATE", txtName->Text->Trim());
            Ui::Info("Programme updated.");
            return true;
        }
        virtual bool DoDelete() override {
            Db::Exec("DELETE FROM programme WHERE ProgrammeID=@p0", gcnew array<Object^>{ selectedId });
            Audit::Log(user, "PROGRAMME_DELETE", "id " + Convert::ToString(selectedId));
            Ui::Info("Programme deleted.");
            return true;
        }
    };

    // ------------------------------------------------------------------ Course
    public ref class frmCourse : public CrudForm {
    private:
        ComboBox^ cboProgramme;
        ComboBox^ cboLevel;
        ComboBox^ cboSemester;
        TextBox^  txtCode;
        TextBox^  txtTitle;
        ComboBox^ cboCredits;
    public:
        frmCourse(AuthUser^ u) : CrudForm("Courses", "Courses offered by each programme, by level and semester.", u) { Init(); }
    protected:
        virtual void BuildFields() override {
            cboProgramme = AddCombo("Programme", nullptr);
            Ui::LoadCombo(cboProgramme, Db::Query(
                "SELECT ProgrammeID AS Id, CONCAT(ProgrammeType, ' ', Name) AS Name FROM programme ORDER BY Name"));
            cboLevel = AddCombo("Level", gcnew array<Object^>{ "100", "200", "300", "400", "500", "600", "700" });
            cboSemester = AddCombo("Semester", gcnew array<Object^>{ "Semester 1", "Semester 2", "Summer" });
            txtCode = AddText("Course code (e.g. CSIS 345)");
            txtTitle = AddText("Course title");
            cboCredits = AddCombo("Credits", gcnew array<Object^>{ "1", "2", "3", "4" });
        }

        virtual void ReloadGrid(String^ s) override {
            BindGrid(Db::Query(
                "SELECT c.CourseID AS Id, c.ProgrammeID AS _ProgId, c.CourseCode, c.CourseTitle, "
                "CONCAT(p.ProgrammeType, ' ', p.Name) AS Programme, c.CourseLevel, c.Semester, c.Credits "
                "FROM course c JOIN programme p ON p.ProgrammeID = c.ProgrammeID "
                "WHERE c.CourseCode LIKE @p0 OR c.CourseTitle LIKE @p0 OR p.Name LIKE @p0 "
                "ORDER BY c.CourseCode LIMIT 500", gcnew array<Object^>{ "%" + s + "%" }));
        }
        virtual void ClearFields() override {
            cboProgramme->SelectedIndex = -1; cboLevel->SelectedIndex = -1; cboSemester->SelectedIndex = -1;
            txtCode->Clear(); txtTitle->Clear(); cboCredits->SelectedIndex = -1;
        }
        virtual void FillFromRow(DataGridViewRow^ row) override {
            Ui::SelectById(cboProgramme, Convert::ToInt32(row->Cells["_ProgId"]->Value));
            cboLevel->SelectedItem = Ui::Str(row->Cells["CourseLevel"]->Value);
            cboSemester->SelectedItem = Ui::Str(row->Cells["Semester"]->Value);
            txtCode->Text = Ui::Str(row->Cells["CourseCode"]->Value);
            txtTitle->Text = Ui::Str(row->Cells["CourseTitle"]->Value);
            cboCredits->SelectedItem = Ui::Str(row->Cells["Credits"]->Value);
        }

    private:
        bool Check() {
            if (Ui::SelectedId(cboProgramme) == 0) { Ui::Warn("Select a programme."); return false; }
            if (cboLevel->SelectedIndex < 0) { Ui::Warn("Select the level."); return false; }
            if (cboSemester->SelectedIndex < 0) { Ui::Warn("Select the semester."); return false; }
            txtCode->Text = txtCode->Text->Trim()->ToUpper();
            if (!System::Text::RegularExpressions::Regex::IsMatch(txtCode->Text, "^[A-Z]{2,6} ?[0-9]{3}$")) {
                Ui::Warn("Course code must look like CSIS 345."); return false;
            }
            if (txtTitle->Text->Trim()->Length == 0) { Ui::Warn("Enter the course title."); return false; }
            if (cboCredits->SelectedIndex < 0) { Ui::Warn("Select the course credit."); return false; }
            return true;
        }
        array<Object^>^ Args(bool withId) {
            if (withId)
                return gcnew array<Object^>{ Ui::SelectedId(cboProgramme), Convert::ToInt32(cboLevel->SelectedItem),
                    cboSemester->SelectedItem->ToString(), txtCode->Text, txtTitle->Text->Trim(),
                    Convert::ToInt32(cboCredits->SelectedItem), selectedId };
            return gcnew array<Object^>{ Ui::SelectedId(cboProgramme), Convert::ToInt32(cboLevel->SelectedItem),
                cboSemester->SelectedItem->ToString(), txtCode->Text, txtTitle->Text->Trim(),
                Convert::ToInt32(cboCredits->SelectedItem) };
        }
    protected:
        virtual bool DoSave() override {
            if (!Check()) return false;
            Db::Exec("INSERT INTO course(ProgrammeID, CourseLevel, Semester, CourseCode, CourseTitle, Credits) "
                     "VALUES (@p0,@p1,@p2,@p3,@p4,@p5)", Args(false));
            Audit::Log(user, "COURSE_ADD", txtCode->Text);
            Ui::Info("Course saved.");
            return true;
        }
        virtual bool DoUpdate() override {
            if (!Check()) return false;
            Db::Exec("UPDATE course SET ProgrammeID=@p0, CourseLevel=@p1, Semester=@p2, CourseCode=@p3, "
                     "CourseTitle=@p4, Credits=@p5 WHERE CourseID=@p6", Args(true));
            Audit::Log(user, "COURSE_UPDATE", txtCode->Text);
            Ui::Info("Course updated.");
            return true;
        }
        /// Data integrity: the FK (ON DELETE RESTRICT) refuses to delete a course
        /// that has registrations; DbError() explains that to the user.
        virtual bool DoDelete() override {
            Db::Exec("DELETE FROM course WHERE CourseID=@p0", gcnew array<Object^>{ selectedId });
            Audit::Log(user, "COURSE_DELETE", "id " + Convert::ToString(selectedId));
            Ui::Info("Course deleted.");
            return true;
        }
    };

    // ------------------------------------------------------------------ Faculty course assignment
    public ref class frmCourseAssignment : public CrudForm {
    private:
        ComboBox^ cboFaculty;
        ComboBox^ cboCourse;
        TextBox^  txtYear;
        ComboBox^ cboSemester;
    public:
        frmCourseAssignment(AuthUser^ u) : CrudForm("Course Assignment", "Assign faculty to the courses they teach (only they can grade them).", u) { Init(); }
    protected:
        virtual void BuildFields() override {
            cboFaculty = AddCombo("Faculty member", nullptr);
            Ui::LoadCombo(cboFaculty, Db::Query(
                "SELECT f.PersonID AS Id, CONCAT(p.FirstName,' ',p.LastName,' (',f.StaffNumber,')') AS Name "
                "FROM faculty f JOIN person p ON p.PersonID = f.PersonID ORDER BY p.LastName"));
            cboCourse = AddCombo("Course", nullptr);
            Ui::LoadCombo(cboCourse, Db::Query(
                "SELECT CourseID AS Id, CONCAT(CourseCode,' - ',CourseTitle) AS Name FROM course ORDER BY CourseCode"));
            txtYear = AddText("Academic year (e.g. 2026/2027)");
            txtYear->Text = Ui::CurrentAcademicYear();
            cboSemester = AddCombo("Semester", gcnew array<Object^>{ "Semester 1", "Semester 2", "Summer" });
        }

        virtual void ReloadGrid(String^ s) override {
            BindGrid(Db::Query(
                "SELECT a.AssignmentID AS Id, a.FacultyID AS _FacId, a.CourseID AS _CourseId, "
                "CONCAT(p.FirstName,' ',p.LastName) AS Faculty, CONCAT(c.CourseCode,' - ',c.CourseTitle) AS Course, "
                "a.AcademicYear, a.Semester FROM faculty_course a "
                "JOIN person p ON p.PersonID = a.FacultyID JOIN course c ON c.CourseID = a.CourseID "
                "WHERE p.LastName LIKE @p0 OR c.CourseCode LIKE @p0 OR a.AcademicYear LIKE @p0 "
                "ORDER BY a.AcademicYear DESC, c.CourseCode LIMIT 500", gcnew array<Object^>{ "%" + s + "%" }));
        }
        virtual void ClearFields() override {
            cboFaculty->SelectedIndex = -1; cboCourse->SelectedIndex = -1;
            txtYear->Text = Ui::CurrentAcademicYear(); cboSemester->SelectedIndex = -1;
        }
        virtual void FillFromRow(DataGridViewRow^ row) override {
            Ui::SelectById(cboFaculty, Convert::ToInt32(row->Cells["_FacId"]->Value));
            Ui::SelectById(cboCourse, Convert::ToInt32(row->Cells["_CourseId"]->Value));
            txtYear->Text = Ui::Str(row->Cells["AcademicYear"]->Value);
            cboSemester->SelectedItem = Ui::Str(row->Cells["Semester"]->Value);
        }

    private:
        bool Check() {
            if (Ui::SelectedId(cboFaculty) == 0) { Ui::Warn("Select a faculty member."); return false; }
            if (Ui::SelectedId(cboCourse) == 0) { Ui::Warn("Select a course."); return false; }
            if (!Ui::IsAcademicYear(txtYear->Text->Trim())) { Ui::Warn("Academic year must look like 2026/2027."); return false; }
            if (cboSemester->SelectedIndex < 0) { Ui::Warn("Select the semester."); return false; }
            return true;
        }
    protected:
        virtual bool DoSave() override {
            if (!Check()) return false;
            Db::Exec("INSERT INTO faculty_course(FacultyID, CourseID, AcademicYear, Semester) VALUES (@p0,@p1,@p2,@p3)",
                gcnew array<Object^>{ Ui::SelectedId(cboFaculty), Ui::SelectedId(cboCourse), txtYear->Text->Trim(),
                    cboSemester->SelectedItem->ToString() });
            Audit::Log(user, "ASSIGNMENT_ADD", cboCourse->Text + " / " + cboFaculty->Text);
            Ui::Info("Assignment saved.");
            return true;
        }
        virtual bool DoUpdate() override {
            if (!Check()) return false;
            Db::Exec("UPDATE faculty_course SET FacultyID=@p0, CourseID=@p1, AcademicYear=@p2, Semester=@p3 WHERE AssignmentID=@p4",
                gcnew array<Object^>{ Ui::SelectedId(cboFaculty), Ui::SelectedId(cboCourse), txtYear->Text->Trim(),
                    cboSemester->SelectedItem->ToString(), selectedId });
            Audit::Log(user, "ASSIGNMENT_UPDATE", "id " + Convert::ToString(selectedId));
            Ui::Info("Assignment updated.");
            return true;
        }
        virtual bool DoDelete() override {
            Db::Exec("DELETE FROM faculty_course WHERE AssignmentID=@p0", gcnew array<Object^>{ selectedId });
            Audit::Log(user, "ASSIGNMENT_DELETE", "id " + Convert::ToString(selectedId));
            Ui::Info("Assignment removed.");
            return true;
        }
    };
}
