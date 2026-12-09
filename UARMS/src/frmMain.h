#pragma once
// ============================================================================
// frmMain.h  -  application shell: sidebar navigation + content host.
// The sidebar only contains the pages the signed-in role may use
// (role based access control); each page is hosted inside the content panel.
// ============================================================================
#include "frmLogin.h"
#include "frmSetup.h"
#include "frmPeople.h"
#include "frmAcademic.h"
#include "frmReports.h"

namespace UARMS {

    public ref class frmMain : public Form {
    private:
        AuthUser^                       user;
        Panel^                          content;
        Form^                           current;
        FlowLayoutPanel^                nav;
        Label^                          lblPage;
        Button^                         activeBtn;
        Dictionary<String^, Button^>^   navButtons;
        bool                            loggedOut;

    public:
        /// True when the user chose "Sign out" (the program then shows the login again).
        property bool LoggedOut { bool get() { return loggedOut; } }

        frmMain(AuthUser^ u) {
            user = u;
            current = nullptr;
            activeBtn = nullptr;
            loggedOut = false;
            navButtons = gcnew Dictionary<String^, Button^>();

            this->Text = "UARMS - University Academic Record Management System";
            this->WindowState = FormWindowState::Maximized;
            this->MinimumSize = Ui::Sz(1100, 700);
            this->BackColor = Ui::Back();
            this->Font = Ui::Fnt(9.5f, false);

            // ----- content host -----
            content = gcnew Panel();
            content->Dock = DockStyle::Fill;

            // ----- header -----
            Panel^ header = gcnew Panel();
            header->Dock = DockStyle::Top;
            header->Height = 60;
            header->BackColor = Color::White;
            lblPage = Ui::MakeLabel("Dashboard", 15.0f, true, Ui::Ink());
            lblPage->AutoSize = false;
            lblPage->Dock = DockStyle::Fill;
            lblPage->TextAlign = ContentAlignment::MiddleLeft;
            lblPage->Padding = Ui::Pad(24, 0, 0, 0);
            Label^ lblUser = Ui::MakeLabel(user->FullName + "  |  " + user->RoleName, 9.5f, false, Ui::Muted());
            lblUser->AutoSize = false;
            lblUser->Width = 300;
            lblUser->Dock = DockStyle::Right;
            lblUser->TextAlign = ContentAlignment::MiddleRight;
            Button^ btnOut = Ui::MakeButton("Sign out", false, 100);
            btnOut->Dock = DockStyle::Right;
            btnOut->Click += gcnew EventHandler(this, &frmMain::btnSignOut_Click);
            Panel^ pad = gcnew Panel();
            pad->Dock = DockStyle::Right;
            pad->Width = 16;
            header->Controls->Add(lblPage);
            header->Controls->Add(lblUser);
            header->Controls->Add(pad);
            header->Controls->Add(btnOut);

            // ----- sidebar -----
            Panel^ side = gcnew Panel();
            side->Dock = DockStyle::Left;
            side->Width = 250;
            side->BackColor = Ui::Sidebar();
            Panel^ brand = gcnew Panel();
            brand->Dock = DockStyle::Top;
            brand->Height = 74;
            Label^ b1 = Ui::MakeLabel("UARMS", 18.0f, true, Color::White);
            b1->Location = Ui::Pt(20, 14);
            Label^ b2 = Ui::MakeLabel("Academic Records", 8.5f, false, Color::FromArgb(150, 156, 172));
            b2->Location = Ui::Pt(22, 46);
            brand->Controls->Add(b1);
            brand->Controls->Add(b2);

            nav = gcnew FlowLayoutPanel();
            nav->Dock = DockStyle::Fill;
            nav->FlowDirection = FlowDirection::TopDown;
            nav->WrapContents = false;
            nav->AutoScroll = true;
            side->Controls->Add(nav);
            side->Controls->Add(brand);

            // Fill first, edges afterwards (dock order)
            this->Controls->Add(content);
            this->Controls->Add(side);
            this->Controls->Add(header);

            BuildMenu();
            this->FormClosing += gcnew FormClosingEventHandler(this, &frmMain::frmMain_FormClosing);
            OpenPage("dashboard");

            Ui::ApplyIcon(this);
        }

    private:
        // ---------------------------------------------------------------- menu per role
        void BuildMenu() {
            AddNav("Dashboard", "dashboard");
            if (user->IsAdmin) {
                AddSection("People");
                AddNav("Students", "students");
                AddNav("Faculty", "faculty");
                AddNav("Admin Staff", "admins");
                AddNav("User Accounts", "users");
                AddSection("Academics");
                AddNav("Departments", "departments");
                AddNav("Programmes", "programmes");
                AddNav("Courses", "courses");
                AddNav("Course Assignment", "assignments");
                AddSection("Registry");
                AddNav("Course Registration", "registration");
                AddNav("Enter Grades", "grades");
                AddNav("Fees", "fees");
                AddSection("Reports");
                AddNav("Transcripts", "transcript");
                AddNav("Graduating List", "graduating");
                AddNav("Audit Log", "audit");
            }
            else if (user->IsFaculty) {
                AddSection("Teaching");
                AddNav("Enter Grades", "grades");
            }
            else {
                AddSection("My Studies");
                AddNav("Course Registration", "registration");
                AddNav("My Transcript", "transcript");
                AddNav("My Fees", "fees");
            }
            AddSection("Account");
            AddNav("Change Password", "password");
        }

        void AddSection(String^ text) {
            Label^ l = Ui::MakeLabel(text->ToUpper(), 8.0f, true, Color::FromArgb(116, 122, 138));
            l->Margin = Ui::Pad(20, 16, 0, 6);
            nav->Controls->Add(l);
        }

        void AddNav(String^ text, String^ key) {
            Button^ b = gcnew Button();
            b->Text = text;
            b->Tag = key;
            b->Width = 236;
            b->Height = 40;
            b->FlatStyle = FlatStyle::Flat;
            b->FlatAppearance->BorderSize = 0;
            b->FlatAppearance->MouseOverBackColor = Color::FromArgb(45, 49, 62);
            b->BackColor = Ui::Sidebar();
            b->ForeColor = Color::FromArgb(205, 209, 220);
            b->Font = Ui::Fnt(10.0f, false);
            b->TextAlign = ContentAlignment::MiddleLeft;
            b->Padding = Ui::Pad(16, 0, 0, 0);
            b->Margin = Ui::Pad(8, 0, 0, 2);
            b->Cursor = Cursors::Hand;
            b->Click += gcnew EventHandler(this, &frmMain::nav_Click);
            nav->Controls->Add(b);
            navButtons->Add(key, b);
        }

        void SetActive(Button^ b) {
            if (activeBtn != nullptr) {
                activeBtn->BackColor = Ui::Sidebar();
                activeBtn->ForeColor = Color::FromArgb(205, 209, 220);
            }
            activeBtn = b;
            b->BackColor = Ui::Accent();
            b->ForeColor = Color::White;
            lblPage->Text = b->Text;
        }

        // ---------------------------------------------------------------- navigation
        void nav_Click(Object^ sender, EventArgs^ e) {
            Button^ b = safe_cast<Button^>(sender);
            OpenPage(b->Tag->ToString());
        }

        void OpenPage(String^ key) {
            if (key == "password") {
                frmChangePassword^ dlg = gcnew frmChangePassword(user);
                dlg->ShowDialog();
                return;
            }
            Form^ f = nullptr;
            try {
                if (key == "dashboard")         f = gcnew frmDashboard(user);
                else if (key == "students")     f = gcnew frmStudent(user);
                else if (key == "faculty")      f = gcnew frmFaculty(user);
                else if (key == "admins")       f = gcnew frmAdminStaff(user);
                else if (key == "users")        f = gcnew frmUsers(user);
                else if (key == "departments")  f = gcnew frmDepartment(user);
                else if (key == "programmes")   f = gcnew frmProgramme(user);
                else if (key == "courses")      f = gcnew frmCourse(user);
                else if (key == "assignments")  f = gcnew frmCourseAssignment(user);
                else if (key == "registration") f = gcnew frmRegistration(user);
                else if (key == "grades")       f = gcnew frmGrades(user);
                else if (key == "fees")         f = gcnew frmFees(user);
                else if (key == "transcript")   f = gcnew frmTranscript(user);
                else if (key == "graduating")   f = gcnew frmGraduatingList(user);
                else if (key == "audit")        f = gcnew frmAuditLog(user);
            }
            catch (Exception^ ex) {
                Ui::DbError(ex);
                return;
            }
            if (f == nullptr || !navButtons->ContainsKey(key)) return;

            if (current != nullptr) current->Close();
            current = f;
            f->TopLevel = false;
            f->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
            f->Dock = DockStyle::Fill;
            content->Controls->Add(f);
            f->Show();
            SetActive(navButtons[key]);
        }

        void btnSignOut_Click(Object^ sender, EventArgs^ e) {
            if (!Ui::Confirm("Sign out of UARMS?")) return;
            Audit::Log(user, "LOGOUT", user->Email);
            loggedOut = true;
            this->Close();
        }

        void frmMain_FormClosing(Object^ sender, FormClosingEventArgs^ e) {
            if (loggedOut) return;
            if (!Ui::Confirm("Do you want to exit UARMS?")) e->Cancel = true;
        }
    };
}
