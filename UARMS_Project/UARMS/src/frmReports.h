#pragma once
// ============================================================================
// frmReports.h  -  Transcript, Graduating List, Audit Log, Dashboard
// ============================================================================
#include "BaseForms.h"

namespace UARMS {

    // ------------------------------------------------------------------ Transcript
    public ref class frmTranscript : public ReportForm {
    private:
        TextBox^   txtStudentNo;
        DataRow^   info;           // student header (name, number, programme ...)
        DataTable^ rows;           // course lines
        String^    summaryText;

    public:
        frmTranscript(AuthUser^ u) : ReportForm("Academic Transcript",
            "Official record of courses, grades and cumulative GPA.", u) {
            info = nullptr; rows = nullptr; summaryText = "";
            if (!user->IsStudent) {
                AddToolLabel("Student no.");
                txtStudentNo = AddToolText(130);
            }
            Button^ btnGen = AddToolButton("Generate", true);
            Button^ btnExp = AddToolButton("Open printable", false);
            btnExp->Width = 150;
            btnGen->Click += gcnew EventHandler(this, &frmTranscript::btnGenerate_Click);
            btnExp->Click += gcnew EventHandler(this, &frmTranscript::btnExport_Click);
            if (user->IsStudent) Generate();
        }

    private:
        void btnGenerate_Click(Object^ sender, EventArgs^ e) { Generate(); }

        void Generate() {
            int sid = user->IsStudent ? user->PersonId : Ui::StudentIdByNumber(txtStudentNo->Text);
            if (sid == 0) { Ui::Warn("Student number not found."); return; }
            try {
                DataTable^ h = Db::Query(
                    "SELECT st.StudentNumber, CONCAT(p.FirstName,' ',p.LastName) AS Name, p.DateOfBirth, "
                    "CONCAT(pr.ProgrammeType,' ',pr.Name) AS Programme, d.Name AS Department, st.CurrentLevel, "
                    "st.Status, st.EntryYear FROM student st JOIN person p ON p.PersonID = st.PersonID "
                    "JOIN programme pr ON pr.ProgrammeID = st.ProgrammeID "
                    "JOIN department d ON d.DepartmentID = pr.DepartmentID WHERE st.PersonID = @p0",
                    gcnew array<Object^>{ sid });
                if (h->Rows->Count == 0) { Ui::Warn("Student record not found."); return; }
                info = Db::Row(h, 0);

                rows = Db::Query(
                    "SELECT e.AcademicYear, e.Semester, c.CourseCode AS Code, c.CourseTitle AS Title, c.Credits, "
                    "g.Score, g.LetterGrade AS Grade, g.GradePoint AS Points "
                    "FROM enrollment e JOIN course c ON c.CourseID = e.CourseID "
                    "JOIN grade g ON g.EnrollmentID = e.EnrollmentID WHERE e.StudentID = @p0 "
                    "ORDER BY e.AcademicYear, e.Semester, c.CourseCode", gcnew array<Object^>{ sid });
                Ui::BindGrid(grid, rows);

                DataTable^ g = Db::Query("SELECT CreditsAttempted, CreditsEarned, GPA FROM v_student_gpa WHERE StudentID=@p0",
                    gcnew array<Object^>{ sid });
                summaryText = "Student: " + Ui::Str(info["Name"]) + " (" + Ui::Str(info["StudentNumber"]) + ")    "
                    "Credits attempted: " + Ui::Str(Db::Row(g, 0)["CreditsAttempted"]) +
                    "    Credits earned: " + Ui::Str(Db::Row(g, 0)["CreditsEarned"]) +
                    "    Cumulative GPA: " + Ui::Str(Db::Row(g, 0)["GPA"]);
                summary->Text = summaryText;
                Audit::Log(user, "TRANSCRIPT_VIEW", Ui::Str(info["StudentNumber"]));
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }

        static String^ Enc(Object^ o) { return System::Net::WebUtility::HtmlEncode(Ui::Str(o)); }

        void btnExport_Click(Object^ sender, EventArgs^ e) {
            if (info == nullptr || rows == nullptr) { Ui::Warn("Generate a transcript first."); return; }
            StringBuilder^ sb = gcnew StringBuilder();
            sb->Append("<html><head><meta charset='utf-8'><title>Transcript</title><style>"
                "body{font-family:Segoe UI,Arial;margin:40px;color:#222}h1{color:#8f1d34;margin:0}"
                "table{border-collapse:collapse;width:100%;margin-top:16px}"
                "th,td{border:1px solid #ccc;padding:6px 10px;text-align:left;font-size:13px}"
                "th{background:#f3f4f7}.meta td{border:none;padding:2px 14px 2px 0}.sum{margin-top:18px;font-weight:bold}"
                "</style></head><body><h1>University Academic Record Management System</h1>"
                "<h3>Official Academic Transcript</h3><table class='meta'>");
            sb->Append("<tr><td><b>Name</b></td><td>" + Enc(info["Name"]) + "</td><td><b>Student No.</b></td><td>" + Enc(info["StudentNumber"]) + "</td></tr>");
            sb->Append("<tr><td><b>Programme</b></td><td>" + Enc(info["Programme"]) + "</td><td><b>Department</b></td><td>" + Enc(info["Department"]) + "</td></tr>");
            sb->Append("<tr><td><b>Entry year</b></td><td>" + Enc(info["EntryYear"]) + "</td><td><b>Status</b></td><td>" + Enc(info["Status"]) + "</td></tr></table>");
            sb->Append("<table><tr><th>Academic year</th><th>Semester</th><th>Code</th><th>Title</th><th>Credits</th><th>Score</th><th>Grade</th><th>Points</th></tr>");
            for each (DataRow^ r in rows->Rows) {
                sb->Append("<tr><td>" + Enc(r["AcademicYear"]) + "</td><td>" + Enc(r["Semester"]) + "</td><td>" + Enc(r["Code"]) +
                    "</td><td>" + Enc(r["Title"]) + "</td><td>" + Enc(r["Credits"]) + "</td><td>" + Enc(r["Score"]) +
                    "</td><td>" + Enc(r["Grade"]) + "</td><td>" + Enc(r["Points"]) + "</td></tr>");
            }
            DateTime now = DateTime::Now;
            sb->Append("</table><p class='sum'>" + System::Net::WebUtility::HtmlEncode(summaryText) + "</p><p>Generated on " +
                now.ToString("dd MMM yyyy HH:mm") + " by UARMS. Use the browser's Print > Save as PDF.</p></body></html>");
            String^ path = System::IO::Path::Combine(System::IO::Path::GetTempPath(),
                "Transcript_" + Ui::Str(info["StudentNumber"]) + ".html");
            System::IO::File::WriteAllText(path, sb->ToString(), Encoding::UTF8);
            System::Diagnostics::Process::Start(path);
        }
    };

    // ------------------------------------------------------------------ Graduating list
    public ref class frmGraduatingList : public ReportForm {
    private:
        ComboBox^ cboProgramme;
    public:
        frmGraduatingList(AuthUser^ u) : ReportForm("Graduating List",
            "Students who earned the credits required by their programme with a GPA of at least 2.0.", u) {
            AddToolLabel("Programme");
            cboProgramme = AddToolCombo(300);
            DataTable^ dt = Db::Query("SELECT ProgrammeID AS Id, CONCAT(ProgrammeType,' ',Name) AS Name FROM programme ORDER BY Name");
            DataRow^ all = dt->NewRow();
            all["Id"] = 0;
            all["Name"] = "All programmes";
            dt->Rows->InsertAt(all, 0);
            Ui::LoadCombo(cboProgramme, dt);
            cboProgramme->SelectedIndex = 0;
            Button^ btnGen = AddToolButton("Generate", true);
            Button^ btnCsv = AddToolButton("Export CSV", false);
            btnGen->Click += gcnew EventHandler(this, &frmGraduatingList::btnGenerate_Click);
            btnCsv->Click += gcnew EventHandler(this, &frmGraduatingList::btnCsv_Click);
            Generate();
        }
    private:
        void btnGenerate_Click(Object^ sender, EventArgs^ e) { Generate(); }
        void btnCsv_Click(Object^ sender, EventArgs^ e) { Ui::ExportGridCsv(grid, "GraduatingList.csv"); }

        void Generate() {
            try {
                DataTable^ dt = Db::Query(
                    "SELECT st.StudentNumber, CONCAT(p.LastName,', ',p.FirstName) AS Name, "
                    "CONCAT(pr.ProgrammeType,' ',pr.Name) AS Programme, v.CreditsEarned, v.GPA, "
                    "CASE WHEN v.GPA >= 3.6 THEN 'First Class' WHEN v.GPA >= 3.0 THEN 'Second Class Upper' "
                    "WHEN v.GPA >= 2.5 THEN 'Second Class Lower' WHEN v.GPA >= 2.0 THEN 'Third Class' ELSE 'Pass' END AS GraduatingClass "
                    "FROM student st JOIN person p ON p.PersonID = st.PersonID "
                    "JOIN programme pr ON pr.ProgrammeID = st.ProgrammeID "
                    "JOIN v_student_gpa v ON v.StudentID = st.PersonID "
                    "WHERE st.Status = 'Active' AND v.CreditsEarned >= pr.CreditsRequired AND v.GPA >= 2.0 "
                    "AND (@p0 = 0 OR pr.ProgrammeID = @p0) ORDER BY v.GPA DESC, p.LastName",
                    gcnew array<Object^>{ Ui::SelectedId(cboProgramme) });
                Ui::BindGrid(grid, dt);
                summary->Text = Convert::ToString(dt->Rows->Count) + " qualified student(s)";
                Audit::Log(user, "GRADUATING_LIST", cboProgramme->Text);
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }
    };

    // ------------------------------------------------------------------ Audit log
    public ref class frmAuditLog : public ReportForm {
    private:
        TextBox^ txtSearch;
    public:
        frmAuditLog(AuthUser^ u) : ReportForm("Audit Log", "Who did what, and when (latest 500 events).", u) {
            AddToolLabel("Search");
            txtSearch = AddToolText(240);
            Button^ btn = AddToolButton("Refresh", true);
            btn->Click += gcnew EventHandler(this, &frmAuditLog::btn_Click);
            Reload();
        }
    private:
        void btn_Click(Object^ sender, EventArgs^ e) { Reload(); }
        void Reload() {
            try {
                String^ s = "%" + txtSearch->Text->Trim() + "%";
                Ui::BindGrid(grid, Db::Query(
                    "SELECT a.LogID AS Id, a.CreatedAt, COALESCE(CONCAT(p.FirstName,' ',p.LastName), '(unknown)') AS PerformedBy, "
                    "a.Action, a.Details FROM audit_log a LEFT JOIN users u ON u.UserID = a.UserID "
                    "LEFT JOIN person p ON p.PersonID = u.PersonID "
                    "WHERE a.Action LIKE @p0 OR a.Details LIKE @p0 OR p.LastName LIKE @p0 "
                    "ORDER BY a.LogID DESC LIMIT 500", gcnew array<Object^>{ s }));
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }
    };

    // ------------------------------------------------------------------ Dashboard
    public ref class frmDashboard : public Form {
    private:
        FlowLayoutPanel^ cards;
    public:
        frmDashboard(AuthUser^ u) {
            this->BackColor = Ui::Back();
            this->Padding = Ui::Pad(24, 16, 24, 20);
            this->Font = Ui::Fnt(9.5f, false);

            Panel^ head = gcnew Panel();
            head->Dock = DockStyle::Top;
            head->Height = 78;
            Label^ hi = Ui::MakeLabel("Hello, " + u->FirstName, 20.0f, true, Ui::Ink());
            hi->Location = Ui::Pt(0, 0);
            Label^ sub = Ui::MakeLabel("Signed in as " + u->RoleName + " - " + u->Email, 10.0f, false, Ui::Muted());
            sub->Location = Ui::Pt(2, 42);
            head->Controls->Add(hi);
            head->Controls->Add(sub);

            cards = gcnew FlowLayoutPanel();
            cards->Dock = DockStyle::Fill;
            cards->AutoScroll = true;

            this->Controls->Add(cards);
            this->Controls->Add(head);

            try {
                array<Object^>^ me = gcnew array<Object^>{ u->PersonId };
                if (u->IsAdmin) {
                    AddCard("Students", Ui::ScalarStr("SELECT COUNT(*) FROM student", nullptr), Ui::Accent());
                    AddCard("Faculty", Ui::ScalarStr("SELECT COUNT(*) FROM faculty", nullptr), Ui::Blue());
                    AddCard("Departments", Ui::ScalarStr("SELECT COUNT(*) FROM department", nullptr), Ui::Green());
                    AddCard("Programmes", Ui::ScalarStr("SELECT COUNT(*) FROM programme", nullptr), Ui::Amber());
                    AddCard("Courses", Ui::ScalarStr("SELECT COUNT(*) FROM course", nullptr), Ui::Blue());
                    AddCard("Registrations", Ui::ScalarStr("SELECT COUNT(*) FROM enrollment", nullptr), Ui::Accent());
                    AddCard("Outstanding fees (GHS)", Ui::Money(Db::Scalar("SELECT COALESCE(SUM(AmountDue-AmountPaid),0) FROM fee", nullptr)), Ui::Amber());
                }
                else if (u->IsFaculty) {
                    AddCard("Assigned courses", Ui::ScalarStr("SELECT COUNT(*) FROM faculty_course WHERE FacultyID=@p0", me), Ui::Accent());
                    AddCard("Students taught", Ui::ScalarStr(
                        "SELECT COUNT(DISTINCT e.StudentID) FROM enrollment e JOIN faculty_course fc ON fc.CourseID=e.CourseID "
                        "AND fc.AcademicYear=e.AcademicYear AND fc.Semester=e.Semester WHERE fc.FacultyID=@p0", me), Ui::Blue());
                }
                else {
                    AddCard("Cumulative GPA", Ui::ScalarStr("SELECT GPA FROM v_student_gpa WHERE StudentID=@p0", me), Ui::Accent());
                    AddCard("Credits earned", Ui::ScalarStr("SELECT CreditsEarned FROM v_student_gpa WHERE StudentID=@p0", me), Ui::Green());
                    AddCard("Fee balance (GHS)", Ui::Money(Db::Scalar("SELECT COALESCE(SUM(AmountDue-AmountPaid),0) FROM fee WHERE StudentID=@p0", me)), Ui::Amber());
                }
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }
    private:
        void AddCard(String^ title, String^ value, Color accent) {
            Panel^ p = Ui::Card();
            p->Size = Ui::Sz(250, 112);
            p->Margin = Ui::Pad(0, 0, 16, 16);
            Panel^ bar = gcnew Panel();
            bar->Dock = DockStyle::Top;
            bar->Height = 5;
            bar->BackColor = accent;
            Label^ v = Ui::MakeLabel(value, 24.0f, true, Ui::Ink());
            v->Location = Ui::Pt(16, 24);
            Label^ t = Ui::MakeLabel(title, 10.0f, false, Ui::Muted());
            t->Location = Ui::Pt(18, 76);
            p->Controls->Add(v);
            p->Controls->Add(t);
            p->Controls->Add(bar);
            cards->Controls->Add(p);
        }
    };
}
