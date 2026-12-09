#pragma once
// ============================================================================
// frmAcademic.h  -  Course registration, grade entry and fees
// ============================================================================
#include "BaseForms.h"

namespace UARMS {

    // ------------------------------------------------------------------ Registration
    /// Students register themselves; admin staff can register on a student's behalf.
    public ref class frmRegistration : public ReportForm {
    private:
        literal int MaxCreditsPerSemester = 21;
        TextBox^       txtStudentNo;
        TextBox^       txtYear;
        ComboBox^      cboSemester;
        DataGridView^  gridReg;
        int            studentId;

    public:
        frmRegistration(AuthUser^ u) : ReportForm("Course Registration",
            "Pick the semester, then register for courses in your programme.", u) {
            studentId = 0;
            if (!user->IsStudent) {
                AddToolLabel("Student no.");
                txtStudentNo = AddToolText(110);
            }
            AddToolLabel("Academic year");
            txtYear = AddToolText(90);
            txtYear->Text = Ui::CurrentAcademicYear();
            AddToolLabel("Semester");
            cboSemester = AddToolCombo(120);
            cboSemester->Items->AddRange(gcnew array<Object^>{ "Semester 1", "Semester 2", "Summer" });
            cboSemester->SelectedIndex = 0;
            Button^ btnLoad = AddToolButton("Show courses", false);
            Button^ btnReg = AddToolButton("Register selected", true);
            btnReg->Width = 150;
            btnLoad->Click += gcnew EventHandler(this, &frmRegistration::btnLoad_Click);
            btnReg->Click += gcnew EventHandler(this, &frmRegistration::btnRegister_Click);

            summary->Visible = false;
            Label^ lbl = Ui::MakeLabel("Available courses (your programme, level and semester)", 10.0f, true, Ui::Ink());
            lbl->Dock = DockStyle::Top;
            lbl->Padding = Ui::Pad(0, 0, 0, 8);
            card->Controls->Add(lbl);

            // bottom card: registered courses + drop button
            Panel^ outer = gcnew Panel();
            outer->Dock = DockStyle::Bottom;
            outer->Height = 270;
            outer->Padding = Ui::Pad(0, 12, 0, 0);
            Panel^ inner = Ui::Card();
            inner->Dock = DockStyle::Fill;
            inner->Padding = Ui::Pad(12);
            gridReg = gcnew DataGridView();
            Ui::StyleGrid(gridReg);
            gridReg->Dock = DockStyle::Fill;
            Panel^ top = gcnew Panel();
            top->Dock = DockStyle::Top;
            top->Height = 42;
            Label^ l2 = Ui::MakeLabel("Registered courses this semester", 10.0f, true, Ui::Ink());
            l2->Location = Ui::Pt(0, 8);
            Button^ btnDrop = Ui::MakeButton("Drop selected", false, 130);
            btnDrop->Dock = DockStyle::Right;
            btnDrop->Click += gcnew EventHandler(this, &frmRegistration::btnDrop_Click);
            top->Controls->Add(l2);
            top->Controls->Add(btnDrop);
            inner->Controls->Add(gridReg);
            inner->Controls->Add(top);
            outer->Controls->Add(inner);
            this->Controls->Add(outer);

            if (user->IsStudent) LoadAll();
        }

    private:
        bool ResolveStudent() {
            if (user->IsStudent) { studentId = user->PersonId; return true; }
            studentId = Ui::StudentIdByNumber(txtStudentNo->Text);
            if (studentId == 0) { Ui::Warn("Student number not found."); return false; }
            return true;
        }

        bool TermOk() {
            if (!Ui::IsAcademicYear(txtYear->Text->Trim())) { Ui::Warn("Academic year must look like 2026/2027."); return false; }
            return true;
        }

        void LoadAll() {
            if (!TermOk() || !ResolveStudent()) return;
            try {
                String^ year = txtYear->Text->Trim();
                String^ sem = cboSemester->SelectedItem->ToString();
                // courses of the student's programme, not above their level, not already registered / passed
                Ui::BindGrid(grid, Db::Query(
                    "SELECT c.CourseID AS Id, c.CourseCode, c.CourseTitle, c.CourseLevel, c.Credits "
                    "FROM course c JOIN student s ON s.ProgrammeID = c.ProgrammeID "
                    "WHERE s.PersonID = @p0 AND c.Semester = @p1 AND c.CourseLevel <= s.CurrentLevel "
                    "AND NOT EXISTS (SELECT 1 FROM enrollment e LEFT JOIN grade g ON g.EnrollmentID = e.EnrollmentID "
                    "  WHERE e.StudentID = s.PersonID AND e.CourseID = c.CourseID "
                    "  AND (e.AcademicYear = @p2 OR g.GradePoint > 0)) "
                    "ORDER BY c.CourseLevel, c.CourseCode",
                    gcnew array<Object^>{ studentId, sem, year }));
                Ui::BindGrid(gridReg, Db::Query(
                    "SELECT e.EnrollmentID AS Id, c.CourseCode, c.CourseTitle, c.Credits, e.Status, g.LetterGrade AS Grade "
                    "FROM enrollment e JOIN course c ON c.CourseID = e.CourseID "
                    "LEFT JOIN grade g ON g.EnrollmentID = e.EnrollmentID "
                    "WHERE e.StudentID = @p0 AND e.AcademicYear = @p1 AND e.Semester = @p2 ORDER BY c.CourseCode",
                    gcnew array<Object^>{ studentId, year, sem }));
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }

        void btnLoad_Click(Object^ sender, EventArgs^ e) { LoadAll(); }

        void btnRegister_Click(Object^ sender, EventArgs^ e) {
            if (!TermOk() || !ResolveStudent()) return;
            if (grid->SelectedRows->Count == 0) { Ui::Warn("Select a course in the 'Available courses' table."); return; }
            DataGridViewRow^ row = grid->SelectedRows[0];
            int courseId = Convert::ToInt32(row->Cells["Id"]->Value);
            int credits = Convert::ToInt32(row->Cells["Credits"]->Value);
            String^ year = txtYear->Text->Trim();
            String^ sem = cboSemester->SelectedItem->ToString();
            try {
                Object^ cur = Db::Scalar(
                    "SELECT COALESCE(SUM(c.Credits),0) FROM enrollment e JOIN course c ON c.CourseID = e.CourseID "
                    "WHERE e.StudentID=@p0 AND e.AcademicYear=@p1 AND e.Semester=@p2",
                    gcnew array<Object^>{ studentId, year, sem });
                if (Convert::ToInt32(cur) + credits > MaxCreditsPerSemester) {
                    Ui::Warn("Registration would exceed the maximum of " + Convert::ToString(MaxCreditsPerSemester) +
                        " credits per semester.");
                    return;
                }
                Db::Exec("INSERT INTO enrollment(StudentID, CourseID, AcademicYear, Semester) VALUES (@p0,@p1,@p2,@p3)",
                    gcnew array<Object^>{ studentId, courseId, year, sem });
                Audit::Log(user, "COURSE_REGISTER", "student " + Convert::ToString(studentId) + ", course " + Convert::ToString(courseId));
                LoadAll();
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }

        void btnDrop_Click(Object^ sender, EventArgs^ e) {
            if (!ResolveStudent()) return;
            if (gridReg->SelectedRows->Count == 0) { Ui::Warn("Select a registered course to drop."); return; }
            int enrId = Convert::ToInt32(gridReg->SelectedRows[0]->Cells["Id"]->Value);
            if (!Ui::Confirm("Drop the selected course?")) return;
            try {
                // only the owner's registration, and only when no grade has been recorded
                int n = Db::Exec(
                    "DELETE e FROM enrollment e LEFT JOIN grade g ON g.EnrollmentID = e.EnrollmentID "
                    "WHERE e.EnrollmentID=@p0 AND e.StudentID=@p1 AND g.GradeID IS NULL",
                    gcnew array<Object^>{ enrId, studentId });
                if (n == 0) Ui::Warn("This course cannot be dropped because a grade has already been recorded.");
                else Audit::Log(user, "COURSE_DROP", "enrollment " + Convert::ToString(enrId));
                LoadAll();
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }
    };

    // ------------------------------------------------------------------ Grades
    /// Faculty grade only the courses assigned to them; admin can grade any course.
    public ref class frmGrades : public ReportForm {
    private:
        TextBox^  txtYear;
        ComboBox^ cboSemester;
        ComboBox^ cboCourse;

    public:
        frmGrades(AuthUser^ u) : ReportForm("Enter Grades",
            "Type scores (0-100). Letter grades and grade points are calculated from the grading scale.", u) {
            AddToolLabel("Academic year");
            txtYear = AddToolText(90);
            txtYear->Text = Ui::CurrentAcademicYear();
            AddToolLabel("Semester");
            cboSemester = AddToolCombo(115);
            cboSemester->Items->AddRange(gcnew array<Object^>{ "Semester 1", "Semester 2", "Summer" });
            cboSemester->SelectedIndex = 0;
            AddToolLabel("Course");
            cboCourse = AddToolCombo(260);
            Button^ btnLoad = AddToolButton("Load students", false);
            Button^ btnSave = AddToolButton("Save grades", true);
            txtYear->Leave += gcnew EventHandler(this, &frmGrades::term_Changed);
            cboSemester->SelectedIndexChanged += gcnew EventHandler(this, &frmGrades::term_Changed);
            btnLoad->Click += gcnew EventHandler(this, &frmGrades::btnLoad_Click);
            btnSave->Click += gcnew EventHandler(this, &frmGrades::btnSave_Click);
            grid->ReadOnly = false;
            grid->DataError += gcnew DataGridViewDataErrorEventHandler(this, &frmGrades::grid_DataError);
            RefreshCourses();
        }

    private:
        void term_Changed(Object^ sender, EventArgs^ e) { RefreshCourses(); }
        void btnLoad_Click(Object^ sender, EventArgs^ e) { LoadStudents(); }
        void btnSave_Click(Object^ sender, EventArgs^ e) { SaveGrades(); }
        void grid_DataError(Object^ sender, DataGridViewDataErrorEventArgs^ e) {
            e->ThrowException = false;
            Ui::Warn("Enter a numeric score between 0 and 100.");
        }

        void RefreshCourses() {
            if (cboSemester->SelectedIndex < 0) return;
            try {
                String^ sem = cboSemester->SelectedItem->ToString();
                DataTable^ dt;
                if (user->IsFaculty) {
                    dt = Db::Query(
                        "SELECT c.CourseID AS Id, CONCAT(c.CourseCode,' - ',c.CourseTitle) AS Name "
                        "FROM faculty_course fc JOIN course c ON c.CourseID = fc.CourseID "
                        "WHERE fc.FacultyID=@p0 AND fc.AcademicYear=@p1 AND fc.Semester=@p2 ORDER BY c.CourseCode",
                        gcnew array<Object^>{ user->PersonId, txtYear->Text->Trim(), sem });
                }
                else {
                    dt = Db::Query(
                        "SELECT CourseID AS Id, CONCAT(CourseCode,' - ',CourseTitle) AS Name FROM course "
                        "WHERE Semester=@p0 ORDER BY CourseCode", gcnew array<Object^>{ sem });
                }
                Ui::LoadCombo(cboCourse, dt);
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }

        void LoadStudents() {
            int courseId = Ui::SelectedId(cboCourse);
            if (courseId == 0) { Ui::Warn("Select a course first (faculty only see courses assigned to them)."); return; }
            try {
                DataTable^ dt = Db::Query(
                    "SELECT e.EnrollmentID AS Id, s.StudentNumber, CONCAT(p.LastName,', ',p.FirstName) AS Name, "
                    "g.Score, g.LetterGrade AS Grade "
                    "FROM enrollment e JOIN student s ON s.PersonID = e.StudentID "
                    "JOIN person p ON p.PersonID = s.PersonID LEFT JOIN grade g ON g.EnrollmentID = e.EnrollmentID "
                    "WHERE e.CourseID=@p0 AND e.AcademicYear=@p1 AND e.Semester=@p2 ORDER BY p.LastName, p.FirstName",
                    gcnew array<Object^>{ courseId, txtYear->Text->Trim(), cboSemester->SelectedItem->ToString() });
                Ui::BindGrid(grid, dt);
                for each (DataGridViewColumn^ c in grid->Columns)
                    c->ReadOnly = !c->Name->Equals("Score");       // only the score is editable
                summary->Text = Convert::ToString(dt->Rows->Count) + " student(s) registered for this course";
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }

        void SaveGrades() {
            grid->EndEdit();
            DataTable^ dt = dynamic_cast<DataTable^>(grid->DataSource);
            int courseId = Ui::SelectedId(cboCourse);
            if (dt == nullptr || courseId == 0) { Ui::Warn("Load a course's students first."); return; }
            String^ year = txtYear->Text->Trim();
            String^ sem = cboSemester->SelectedItem->ToString();
            DbTransaction^ tx = nullptr;
            try {
                if (user->IsFaculty) {                           // authorisation re-checked on the server side
                    Object^ n = Db::Scalar("SELECT COUNT(*) FROM faculty_course WHERE FacultyID=@p0 AND CourseID=@p1 "
                        "AND AcademicYear=@p2 AND Semester=@p3", gcnew array<Object^>{ user->PersonId, courseId, year, sem });
                    if (Convert::ToInt32(n) == 0) { Ui::Error("You are not assigned to this course."); return; }
                }
                tx = gcnew DbTransaction();
                int saved = 0;
                for each (DataRow^ r in dt->Rows) {
                    Object^ v = r["Score"];
                    if (Convert::IsDBNull(v)) continue;
                    double score = Convert::ToDouble(v);
                    if (score < 0 || score > 100)
                        throw gcnew Exception("Score for " + Ui::Str(r["StudentNumber"]) + " must be between 0 and 100.");
                    int enrId = Convert::ToInt32(r["Id"]);
                    tx->Exec(
                        "INSERT INTO grade(EnrollmentID, Score, LetterGrade, GradePoint, GradedBy) "
                        "SELECT @p0, @p1, gs.Letter, gs.Points, @p2 FROM grade_scale gs "
                        "WHERE @p1 BETWEEN gs.MinScore AND gs.MaxScore "
                        "ON DUPLICATE KEY UPDATE Score = VALUES(Score), LetterGrade = VALUES(LetterGrade), "
                        "GradePoint = VALUES(GradePoint), GradedBy = VALUES(GradedBy), GradedOn = NOW()",
                        gcnew array<Object^>{ enrId, score, user->PersonId });
                    tx->Exec("UPDATE enrollment SET Status='Completed' WHERE EnrollmentID=@p0", gcnew array<Object^>{ enrId });
                    saved++;
                }
                tx->Commit();
                Audit::Log(user, "GRADES_SAVED", cboCourse->Text + " " + year + " " + sem + " (" + Convert::ToString(saved) + ")");
                Ui::Info(Convert::ToString(saved) + " grade(s) saved.");
                LoadStudents();
            }
            catch (Exception^ ex) {
                if (tx != nullptr) tx->Rollback();
                Ui::DbError(ex);
            }
        }
    };

    // ------------------------------------------------------------------ Fees
    /// Admin manages fees; a student only sees their own (read-only).
    public ref class frmFees : public CrudForm {
    private:
        TextBox^        txtStudentNo;
        TextBox^        txtYear;
        ComboBox^       cboSemester;
        TextBox^        txtDescription;
        TextBox^        txtDue;
        TextBox^        txtPaid;
        DateTimePicker^ dtpDue;
    public:
        frmFees(AuthUser^ u) : CrudForm("Fees", "Fees charged and payments received per semester.", u) {
            Init();
            if (user->IsStudent) HideEditor();
        }
    protected:
        virtual void BuildFields() override {
            txtStudentNo = AddText("Student number");
            txtYear = AddText("Academic year (e.g. 2026/2027)");
            cboSemester = AddCombo("Semester", gcnew array<Object^>{ "Semester 1", "Semester 2", "Summer" });
            txtDescription = AddText("Description (e.g. Tuition)");
            txtDue = AddText("Amount due");
            txtPaid = AddText("Amount paid");
            dtpDue = AddDate("Due date");
            ClearFields();
        }
        virtual void ReloadGrid(String^ s) override {
            String^ cond = "(st.StudentNumber LIKE @p0 OR p.LastName LIKE @p0 OR f.Description LIKE @p0)";
            array<Object^>^ a = gcnew array<Object^>{ "%" + s + "%" };
            if (user->IsStudent) {
                cond = cond + " AND f.StudentID = @p1";
                a = gcnew array<Object^>{ "%" + s + "%", user->PersonId };
            }
            BindGrid(Db::Query(
                "SELECT f.FeeID AS Id, st.StudentNumber, CONCAT(p.FirstName,' ',p.LastName) AS Name, f.AcademicYear, "
                "f.Semester, f.Description, f.AmountDue, f.AmountPaid, (f.AmountDue - f.AmountPaid) AS Balance, f.DueDate "
                "FROM fee f JOIN student st ON st.PersonID = f.StudentID JOIN person p ON p.PersonID = st.PersonID "
                "WHERE " + cond + " ORDER BY f.DueDate DESC LIMIT 500", a));
        }
        virtual void ClearFields() override {
            txtStudentNo->Clear(); txtYear->Text = Ui::CurrentAcademicYear(); cboSemester->SelectedIndex = 0;
            txtDescription->Clear(); txtDue->Clear(); txtPaid->Text = "0"; dtpDue->Value = DateTime::Today;
        }
        virtual void FillFromRow(DataGridViewRow^ row) override {
            txtStudentNo->Text = Ui::Str(row->Cells["StudentNumber"]->Value);
            txtYear->Text = Ui::Str(row->Cells["AcademicYear"]->Value);
            cboSemester->SelectedItem = Ui::Str(row->Cells["Semester"]->Value);
            txtDescription->Text = Ui::Str(row->Cells["Description"]->Value);
            Decimal due = Convert::ToDecimal(row->Cells["AmountDue"]->Value);
            Decimal paid = Convert::ToDecimal(row->Cells["AmountPaid"]->Value);
            txtDue->Text = due.ToString("0.00");
            txtPaid->Text = paid.ToString("0.00");
            dtpDue->Value = Convert::ToDateTime(row->Cells["DueDate"]->Value);
        }

    private:
        /// Fills args = {studentId, year, semester, description, due, paid, dueDate}; null when invalid.
        array<Object^>^ Collect() {
            int sid = Ui::StudentIdByNumber(txtStudentNo->Text);
            if (sid == 0) { Ui::Warn("Student number not found."); return nullptr; }
            if (!Ui::IsAcademicYear(txtYear->Text->Trim())) { Ui::Warn("Academic year must look like 2026/2027."); return nullptr; }
            if (cboSemester->SelectedIndex < 0) { Ui::Warn("Select the semester."); return nullptr; }
            if (txtDescription->Text->Trim()->Length == 0) { Ui::Warn("Enter a description."); return nullptr; }
            double due = 0, paid = 0;
            if (!Double::TryParse(txtDue->Text->Trim(), due) || due < 0) { Ui::Warn("Amount due must be a valid number."); return nullptr; }
            if (!Double::TryParse(txtPaid->Text->Trim(), paid) || paid < 0) { Ui::Warn("Amount paid must be a valid number."); return nullptr; }
            if (paid > due) { Ui::Warn("Amount paid cannot exceed the amount due."); return nullptr; }
            DateTime d = dtpDue->Value;
            return gcnew array<Object^>{ sid, txtYear->Text->Trim(), cboSemester->SelectedItem->ToString(),
                txtDescription->Text->Trim(), due, paid, d.Date };
        }
    protected:
        virtual bool DoSave() override {
            array<Object^>^ a = Collect();
            if (a == nullptr) return false;
            Db::Exec("INSERT INTO fee(StudentID, AcademicYear, Semester, Description, AmountDue, AmountPaid, DueDate) "
                     "VALUES (@p0,@p1,@p2,@p3,@p4,@p5,@p6)", a);
            Audit::Log(user, "FEE_ADD", txtStudentNo->Text + " " + txtDescription->Text);
            Ui::Info("Fee saved.");
            return true;
        }
        virtual bool DoUpdate() override {
            array<Object^>^ a = Collect();
            if (a == nullptr) return false;
            Db::Exec("UPDATE fee SET StudentID=@p0, AcademicYear=@p1, Semester=@p2, Description=@p3, AmountDue=@p4, "
                     "AmountPaid=@p5, DueDate=@p6 WHERE FeeID=@p7",
                gcnew array<Object^>{ a[0], a[1], a[2], a[3], a[4], a[5], a[6], selectedId });
            Audit::Log(user, "FEE_UPDATE", txtStudentNo->Text + " " + txtDescription->Text);
            Ui::Info("Fee updated.");
            return true;
        }
        virtual bool DoDelete() override {
            Db::Exec("DELETE FROM fee WHERE FeeID=@p0", gcnew array<Object^>{ selectedId });
            Audit::Log(user, "FEE_DELETE", "id " + Convert::ToString(selectedId));
            Ui::Info("Fee deleted.");
            return true;
        }
    };
}
