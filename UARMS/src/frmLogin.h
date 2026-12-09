#pragma once
// ============================================================================
// frmLogin.h  -  sign-in window and change-password dialog
// ============================================================================
#include "Ui.h"

namespace UARMS {

    public ref class frmLogin : public Form {
    private:
        TextBox^   txtEmail;
        TextBox^   txtPassword;
        Label^     lblError;
        CheckBox^  chkShow;
        Button^    btnLogin;
        AuthUser^  authUser;

    public:
        /// The authenticated user (valid when ShowDialog() returned OK).
        property AuthUser^ User { AuthUser^ get() { return authUser; } }

        frmLogin() {
            authUser = nullptr;
            this->Text = "UARMS - Sign in";
            this->ClientSize = Ui::Sz(820, 500);
            this->StartPosition = FormStartPosition::CenterScreen;
            this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::None;
            this->BackColor = Color::White;
            this->Font = Ui::Fnt(10.0f, false);

            // ----- brand panel -----
            Panel^ brand = gcnew Panel();
            brand->Dock = DockStyle::Left;
            brand->Width = 340;
            brand->BackColor = Ui::Accent();
            Label^ logo = Ui::MakeLabel("UARMS", 34.0f, true, Color::White);
            logo->Location = Ui::Pt(36, 150);
            Label^ tag = Ui::MakeLabel("University Academic Record\nManagement System", 12.0f, false,
                Color::FromArgb(245, 214, 220));
            tag->Location = Ui::Pt(40, 216);
            Label^ foot = Ui::MakeLabel("CS313 - Intermediate Computer Programming", 8.5f, false,
                Color::FromArgb(235, 190, 200));
            foot->Location = Ui::Pt(40, 456);
            brand->Controls->Add(logo);
            brand->Controls->Add(tag);
            brand->Controls->Add(foot);

            // ----- sign-in form -----
            Label^ close = Ui::MakeLabel(L"\u00D7", 18.0f, false, Ui::Muted());
            close->Location = Ui::Pt(786, 6);
            close->Cursor = Cursors::Hand;
            close->Click += gcnew EventHandler(this, &frmLogin::btnExit_Click);

            Label^ hello = Ui::MakeLabel("Welcome back", 22.0f, true, Ui::Ink());
            hello->Location = Ui::Pt(400, 86);
            Label^ sub = Ui::MakeLabel("Sign in with your university e-mail.", 10.0f, false, Ui::Muted());
            sub->Location = Ui::Pt(403, 132);

            Label^ l1 = Ui::MakeLabel("E-MAIL", 8.5f, true, Ui::Muted());
            l1->Location = Ui::Pt(402, 182);
            txtEmail = Ui::MakeTextBox(360);
            txtEmail->Font = Ui::Fnt(12.0f, false);
            txtEmail->Location = Ui::Pt(400, 204);

            Label^ l2 = Ui::MakeLabel("PASSWORD", 8.5f, true, Ui::Muted());
            l2->Location = Ui::Pt(402, 256);
            txtPassword = Ui::MakeTextBox(360);
            txtPassword->Font = Ui::Fnt(12.0f, false);
            txtPassword->UseSystemPasswordChar = true;
            txtPassword->Location = Ui::Pt(400, 278);

            chkShow = gcnew CheckBox();
            chkShow->Text = "Show password";
            chkShow->AutoSize = true;
            chkShow->ForeColor = Ui::Muted();
            chkShow->Location = Ui::Pt(402, 320);
            chkShow->CheckedChanged += gcnew EventHandler(this, &frmLogin::chkShow_CheckedChanged);

            lblError = Ui::MakeLabel("", 9.5f, false, Color::FromArgb(190, 30, 45));
            lblError->AutoSize = false;
            lblError->Size = Ui::Sz(360, 36);
            lblError->Location = Ui::Pt(402, 348);

            btnLogin = Ui::MakeButton("Sign in", true, 360);
            btnLogin->Height = 46;
            btnLogin->Font = Ui::Fnt(11.0f, true);
            btnLogin->Location = Ui::Pt(400, 392);
            btnLogin->Click += gcnew EventHandler(this, &frmLogin::btnLogin_Click);

            Label^ lnkExit = Ui::MakeLabel("Exit application", 9.5f, false, Ui::Muted());
            lnkExit->Location = Ui::Pt(402, 450);
            lnkExit->Cursor = Cursors::Hand;
            lnkExit->Click += gcnew EventHandler(this, &frmLogin::btnExit_Click);

            this->Controls->Add(close);
            this->Controls->Add(hello);
            this->Controls->Add(sub);
            this->Controls->Add(l1);
            this->Controls->Add(txtEmail);
            this->Controls->Add(l2);
            this->Controls->Add(txtPassword);
            this->Controls->Add(chkShow);
            this->Controls->Add(lblError);
            this->Controls->Add(btnLogin);
            this->Controls->Add(lnkExit);
            this->Controls->Add(brand);
            this->AcceptButton = btnLogin;      // Enter key signs in

            Ui::ApplyIcon(this);
        }

    private:
        void chkShow_CheckedChanged(Object^ sender, EventArgs^ e) {
            txtPassword->UseSystemPasswordChar = !chkShow->Checked;
        }

        void btnExit_Click(Object^ sender, EventArgs^ e) {
            this->DialogResult = System::Windows::Forms::DialogResult::Cancel;
            this->Close();
        }

        void btnLogin_Click(Object^ sender, EventArgs^ e) {
            String^ email = txtEmail->Text->Trim();
            String^ pwd = txtPassword->Text;
            if (email->Length == 0 || pwd->Length == 0) {
                lblError->Text = "Please enter your e-mail and password.";
                return;
            }
            try {
                String^ err;
                AuthUser^ u = AuthService::Login(email, pwd, err);
                if (u == nullptr) {
                    lblError->Text = err;
                    txtPassword->Clear();
                    txtPassword->Focus();
                    return;
                }
                authUser = u;
                this->DialogResult = System::Windows::Forms::DialogResult::OK;
                this->Close();
            }
            catch (Exception^ ex) {
                Ui::DbError(ex);
            }
        }
    };

    /// Modal dialog: any signed-in user can change their own password.
    public ref class frmChangePassword : public Form {
    private:
        AuthUser^ user;
        TextBox^  txtOld;
        TextBox^  txtNew;
        TextBox^  txtConfirm;

    public:
        frmChangePassword(AuthUser^ u) {
            user = u;
            this->Text = "Change password";
            this->ClientSize = Ui::Sz(380, 330);
            this->StartPosition = FormStartPosition::CenterParent;
            this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
            this->MaximizeBox = false;
            this->MinimizeBox = false;
            this->BackColor = Color::White;
            this->Font = Ui::Fnt(10.0f, false);

            Label^ title = Ui::MakeLabel("Change password", 15.0f, true, Ui::Ink());
            title->Location = Ui::Pt(24, 18);
            txtOld = AddRow("Current password", 62);
            txtNew = AddRow("New password (min 8, letters + numbers)", 124);
            txtConfirm = AddRow("Confirm new password", 186);

            Button^ ok = Ui::MakeButton("Update password", true, 332);
            ok->Location = Ui::Pt(24, 262);
            ok->Click += gcnew EventHandler(this, &frmChangePassword::btnOk_Click);
            this->Controls->Add(title);
            this->Controls->Add(ok);
            this->AcceptButton = ok;
        }

    private:
        TextBox^ AddRow(String^ label, int y) {
            Label^ l = Ui::MakeLabel(label, 8.5f, true, Ui::Muted());
            l->Location = Ui::Pt(26, y);
            TextBox^ t = Ui::MakeTextBox(332);
            t->UseSystemPasswordChar = true;
            t->Location = Ui::Pt(24, y + 20);
            this->Controls->Add(l);
            this->Controls->Add(t);
            return t;
        }

        void btnOk_Click(Object^ sender, EventArgs^ e) {
            if (txtNew->Text != txtConfirm->Text) { Ui::Warn("The new passwords do not match."); return; }
            try {
                String^ err = AuthService::ChangePassword(user->UserId, txtOld->Text, txtNew->Text);
                if (err != nullptr) { Ui::Warn(err); return; }
                Ui::Info("Your password has been updated.");
                this->Close();
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }
    };
}
