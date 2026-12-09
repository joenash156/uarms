#pragma once
// ============================================================================
// frmPeople.h  -  Student / Faculty / Admin staff records and user accounts
//
//   CrudForm
//     +-- PersonForm (abstract)  common Person fields (first name, e-mail ...)
//     |      +-- frmStudent, frmFaculty, frmAdminStaff
//     +-- frmUsers
// ============================================================================
#include "BaseForms.h"
#include "Repositories.h"

namespace UARMS {

    public ref class PersonForm abstract : public CrudForm {
    protected:
        TextBox^        txtFirst;
        TextBox^        txtLast;
        TextBox^        txtOther;
        ComboBox^       cboGender;
        DateTimePicker^ dtpDob;
        TextBox^        txtNationality;
        TextBox^        txtEmail;
        TextBox^        txtPhone;
        TextBox^        txtAddress;

        PersonForm(String^ title, String^ subtitle, AuthUser^ u) : CrudForm(title, subtitle, u) { }

        void AddPersonFields() {
            txtFirst = AddText("First name");
            txtLast = AddText("Last name");
            txtOther = AddText("Other names");
            cboGender = AddCombo("Gender", gcnew array<Object^>{ "Male", "Female", "Other" });
            dtpDob = AddDate("Date of birth");
            dtpDob->MaxDate = DateTime::Today;
            txtNationality = AddText("Nationality");
            txtEmail = AddText("E-mail address");
            txtPhone = AddText("Phone");
            txtAddress = AddText("Residential address");
            ClearPerson();
        }

        void ReadPerson(Person^ p) {
            p->Id = selectedId;
            p->FirstName = txtFirst->Text->Trim();
            p->LastName = txtLast->Text->Trim();
            p->OtherNames = txtOther->Text->Trim();
            p->Gender = (cboGender->SelectedIndex < 0) ? "" : cboGender->SelectedItem->ToString();
            DateTime d = dtpDob->Value;
            p->DateOfBirth = d.Date;
            p->Nationality = txtNationality->Text->Trim();
            p->Email = txtEmail->Text->Trim();
            p->Phone = txtPhone->Text->Trim();
            p->Address = txtAddress->Text->Trim();
        }

        void ShowPerson(Person^ p) {
            txtFirst->Text = p->FirstName;
            txtLast->Text = p->LastName;
            txtOther->Text = p->OtherNames;
            cboGender->SelectedItem = p->Gender;
            dtpDob->Value = p->DateOfBirth;
            txtNationality->Text = p->Nationality;
            txtEmail->Text = p->Email;
            txtPhone->Text = p->Phone;
            txtAddress->Text = p->Address;
        }

        void ClearPerson() {
            txtFirst->Clear(); txtLast->Clear(); txtOther->Clear();
            cboGender->SelectedIndex = 0;
            dtpDob->Value = DateTime(2000, 1, 1);
            txtNationality->Clear(); txtEmail->Clear(); txtPhone->Clear(); txtAddress->Clear();
        }

        /// Shows the generated identifier + temporary password after creating an account.
        void ShowCredentials(Person^ p, String^ pwd) {
            Ui::Info(p->GetRoleName() + " saved.\n\nNumber: " + p->GetIdentifier() + "\nLogin e-mail: " + p->Email +
                "\nTemporary password: " + pwd + "\n\nGive these to the user; they can change the password after signing in.");
        }

        bool GuardSelf() {
            if (selectedId == user->PersonId) { Ui::Warn("You cannot delete your own account."); return false; }
            return true;
        }
    };

    // ------------------------------------------------------------------ Students
    public ref class frmStudent : public PersonForm {
    private:
        ComboBox^ cboProgramme;
        TextBox^  txtEntryYear;
        ComboBox^ cboLevel;
        ComboBox^ cboStatus;
        TextBox^  txtGuardian;
        TextBox^  txtGuardianPhone;
        TextBox^  txtPrevSchool;
    public:
        frmStudent(AuthUser^ u) : PersonForm("Students", "Admission records: capture and maintain student information.", u) { Init(); }
    protected:
        virtual void BuildFields() override {
            AddPersonFields();
            cboProgramme = AddCombo("Programme admitted to", nullptr);
            Ui::LoadCombo(cboProgramme, Db::Query(
                "SELECT ProgrammeID AS Id, CONCAT(ProgrammeType, ' ', Name) AS Name FROM programme ORDER BY Name"));
            txtEntryYear = AddText("Year of entry");
            cboLevel = AddCombo("Current level", gcnew array<Object^>{ "100", "200", "300", "400", "500", "600", "700" });
            cboStatus = AddCombo("Status", gcnew array<Object^>{ "Active", "Suspended", "Deferred", "Graduated", "Withdrawn" });
            txtGuardian = AddText("Guardian / next of kin");
            txtGuardianPhone = AddText("Guardian phone");
            txtPrevSchool = AddText("Previous school");
            ClearFields();
        }
        virtual void ReloadGrid(String^ s) override { BindGrid(StudentRepository::Search(s)); }
        virtual void ClearFields() override {
            ClearPerson();
            cboProgramme->SelectedIndex = -1;
            txtEntryYear->Text = Convert::ToString(DateTime::Now.Year);
            cboLevel->SelectedIndex = 0;
            cboStatus->SelectedIndex = 0;
            txtGuardian->Clear(); txtGuardianPhone->Clear(); txtPrevSchool->Clear();
        }
        virtual void FillFromRow(DataGridViewRow^ row) override {
            Student^ s = StudentRepository::GetById(selectedId);
            if (s == nullptr) return;
            ShowPerson(s);
            Ui::SelectById(cboProgramme, s->ProgrammeId);
            txtEntryYear->Text = Convert::ToString(s->EntryYear);
            cboLevel->SelectedItem = Convert::ToString(s->CurrentLevel);
            cboStatus->SelectedItem = s->Status;
            txtGuardian->Text = s->GuardianName;
            txtGuardianPhone->Text = s->GuardianPhone;
            txtPrevSchool->Text = s->PreviousSchool;
        }

    private:
        Student^ Collect() {
            Student^ s = gcnew Student();
            ReadPerson(s);
            s->ProgrammeId = Ui::SelectedId(cboProgramme);
            int y = 0;
            Int32::TryParse(txtEntryYear->Text->Trim(), y);
            s->EntryYear = y;
            s->CurrentLevel = (cboLevel->SelectedIndex < 0) ? 0 : Convert::ToInt32(cboLevel->SelectedItem);
            s->Status = (cboStatus->SelectedIndex < 0) ? "Active" : cboStatus->SelectedItem->ToString();
            s->GuardianName = txtGuardian->Text->Trim();
            s->GuardianPhone = txtGuardianPhone->Text->Trim();
            s->PreviousSchool = txtPrevSchool->Text->Trim();
            return s;
        }
    protected:
        virtual bool DoSave() override {
            Student^ s = Collect();
            String^ err = s->Validate();                 // polymorphic call
            if (err != nullptr) { Ui::Warn(err); return false; }
            String^ pwd = StudentRepository::Insert(s);
            Audit::Log(user, "STUDENT_ADD", s->ToString());
            ShowCredentials(s, pwd);
            return true;
        }
        virtual bool DoUpdate() override {
            Student^ s = Collect();
            String^ err = s->Validate();
            if (err != nullptr) { Ui::Warn(err); return false; }
            StudentRepository::Update(s);
            Audit::Log(user, "STUDENT_UPDATE", s->ToString());
            Ui::Info("Student updated.");
            return true;
        }
        virtual bool DoDelete() override {
            PersonDao::Delete(selectedId);
            Audit::Log(user, "STUDENT_DELETE", "person id " + Convert::ToString(selectedId));
            Ui::Info("Student deleted.");
            return true;
        }
    };

    // ------------------------------------------------------------------ Faculty
    public ref class frmFaculty : public PersonForm {
    private:
        ComboBox^       cboDept;
        ComboBox^       cboRank;
        TextBox^        txtQualification;
        TextBox^        txtSpecialization;
        DateTimePicker^ dtpHire;
    public:
        frmFaculty(AuthUser^ u) : PersonForm("Faculty", "Academic staff applications: capture and maintain faculty records.", u) { Init(); }
    protected:
        virtual void BuildFields() override {
            AddPersonFields();
            cboDept = AddCombo("Department", nullptr);
            Ui::LoadCombo(cboDept, Db::Query("SELECT DepartmentID AS Id, Name FROM department ORDER BY Name"));
            cboRank = AddCombo("Academic rank", gcnew array<Object^>{ "Assistant Lecturer", "Lecturer", "Senior Lecturer",
                "Associate Professor", "Professor", "Adjunct" });
            txtQualification = AddText("Highest qualification");
            txtSpecialization = AddText("Area of specialization");
            dtpHire = AddDate("Date of appointment");
            ClearFields();
        }
        virtual void ReloadGrid(String^ s) override { BindGrid(FacultyRepository::Search(s)); }
        virtual void ClearFields() override {
            ClearPerson();
            cboDept->SelectedIndex = -1; cboRank->SelectedIndex = 1;
            txtQualification->Clear(); txtSpecialization->Clear();
            dtpHire->Value = DateTime::Today;
        }
        virtual void FillFromRow(DataGridViewRow^ row) override {
            Faculty^ f = FacultyRepository::GetById(selectedId);
            if (f == nullptr) return;
            ShowPerson(f);
            Ui::SelectById(cboDept, f->DepartmentId);
            cboRank->SelectedItem = f->AcademicRank;
            txtQualification->Text = f->Qualification;
            txtSpecialization->Text = f->Specialization;
            dtpHire->Value = f->HireDate;
        }
    private:
        Faculty^ Collect() {
            Faculty^ f = gcnew Faculty();
            ReadPerson(f);
            f->DepartmentId = Ui::SelectedId(cboDept);
            f->AcademicRank = (cboRank->SelectedIndex < 0) ? "" : cboRank->SelectedItem->ToString();
            f->Qualification = txtQualification->Text->Trim();
            f->Specialization = txtSpecialization->Text->Trim();
            DateTime h = dtpHire->Value;
            f->HireDate = h.Date;
            return f;
        }
    protected:
        virtual bool DoSave() override {
            Faculty^ f = Collect();
            String^ err = f->Validate();
            if (err != nullptr) { Ui::Warn(err); return false; }
            String^ pwd = FacultyRepository::Insert(f);
            Audit::Log(user, "FACULTY_ADD", f->ToString());
            ShowCredentials(f, pwd);
            return true;
        }
        virtual bool DoUpdate() override {
            Faculty^ f = Collect();
            String^ err = f->Validate();
            if (err != nullptr) { Ui::Warn(err); return false; }
            FacultyRepository::Update(f);
            Audit::Log(user, "FACULTY_UPDATE", f->ToString());
            Ui::Info("Faculty record updated.");
            return true;
        }
        virtual bool DoDelete() override {
            if (!GuardSelf()) return false;
            PersonDao::Delete(selectedId);
            Audit::Log(user, "FACULTY_DELETE", "person id " + Convert::ToString(selectedId));
            Ui::Info("Faculty record deleted.");
            return true;
        }
    };

    // ------------------------------------------------------------------ Admin staff
    public ref class frmAdminStaff : public PersonForm {
    private:
        TextBox^ txtPosition;
        TextBox^ txtOffice;
    public:
        frmAdminStaff(AuthUser^ u) : PersonForm("Administrative Staff", "Registry and administration staff records.", u) { Init(); }
    protected:
        virtual void BuildFields() override {
            AddPersonFields();
            txtPosition = AddText("Position");
            txtOffice = AddText("Office");
            ClearFields();
        }
        virtual void ReloadGrid(String^ s) override { BindGrid(AdminRepository::Search(s)); }
        virtual void ClearFields() override { ClearPerson(); txtPosition->Clear(); txtOffice->Clear(); }
        virtual void FillFromRow(DataGridViewRow^ row) override {
            AdminStaff^ a = AdminRepository::GetById(selectedId);
            if (a == nullptr) return;
            ShowPerson(a);
            txtPosition->Text = a->Position;
            txtOffice->Text = a->Office;
        }
    private:
        AdminStaff^ Collect() {
            AdminStaff^ a = gcnew AdminStaff();
            ReadPerson(a);
            a->Position = txtPosition->Text->Trim();
            a->Office = txtOffice->Text->Trim();
            return a;
        }
    protected:
        virtual bool DoSave() override {
            AdminStaff^ a = Collect();
            String^ err = a->Validate();
            if (err != nullptr) { Ui::Warn(err); return false; }
            String^ pwd = AdminRepository::Insert(a);
            Audit::Log(user, "ADMIN_ADD", a->ToString());
            ShowCredentials(a, pwd);
            return true;
        }
        virtual bool DoUpdate() override {
            AdminStaff^ a = Collect();
            String^ err = a->Validate();
            if (err != nullptr) { Ui::Warn(err); return false; }
            AdminRepository::Update(a);
            Audit::Log(user, "ADMIN_UPDATE", a->ToString());
            Ui::Info("Staff record updated.");
            return true;
        }
        virtual bool DoDelete() override {
            if (!GuardSelf()) return false;
            PersonDao::Delete(selectedId);
            Audit::Log(user, "ADMIN_DELETE", "person id " + Convert::ToString(selectedId));
            Ui::Info("Staff record deleted.");
            return true;
        }
    };

    // ------------------------------------------------------------------ User accounts
    public ref class frmUsers : public CrudForm {
    private:
        TextBox^  txtName;
        TextBox^  txtEmail;
        ComboBox^ cboStatus;
    public:
        frmUsers(AuthUser^ u) : CrudForm("User Accounts", "Activate, deactivate, unlock or reset passwords. Roles follow the person type.", u) { Init(); }
    protected:
        virtual void BuildFields() override {
            txtName = AddText("Name");   txtName->ReadOnly = true;
            txtEmail = AddText("Login e-mail"); txtEmail->ReadOnly = true;
            cboStatus = AddCombo("Account status", gcnew array<Object^>{ "Active", "Inactive" });
            btnSave->Visible = false;
            btnDelete->Visible = false;
            btnUpdate->Text = "Apply";
            Button^ reset = AddExtraButton("Reset password");
            reset->Click += gcnew EventHandler(this, &frmUsers::btnReset_Click);
        }
        virtual void ReloadGrid(String^ s) override {
            BindGrid(Db::Query(
                "SELECT u.UserID AS Id, CONCAT(p.FirstName,' ',p.LastName) AS Name, p.Email, p.PersonType AS Role, "
                "IF(u.IsActive = 1, 'Active', 'Inactive') AS Status, u.FailedAttempts AS FailedLogins, u.LastLogin "
                "FROM users u JOIN person p ON p.PersonID = u.PersonID "
                "WHERE p.Email LIKE @p0 OR p.FirstName LIKE @p0 OR p.LastName LIKE @p0 "
                "ORDER BY p.LastName LIMIT 500", gcnew array<Object^>{ "%" + s + "%" }));
        }
        virtual void ClearFields() override { txtName->Clear(); txtEmail->Clear(); cboStatus->SelectedIndex = -1; }
        virtual void FillFromRow(DataGridViewRow^ row) override {
            txtName->Text = Ui::Str(row->Cells["Name"]->Value);
            txtEmail->Text = Ui::Str(row->Cells["Email"]->Value);
            cboStatus->SelectedItem = Ui::Str(row->Cells["Status"]->Value);
        }
        virtual bool DoSave() override { return false; }      // accounts are created with the person record
        virtual bool DoDelete() override { return false; }
        virtual bool DoUpdate() override {
            if (cboStatus->SelectedIndex < 0) { Ui::Warn("Select a status."); return false; }
            bool active = cboStatus->SelectedItem->ToString() == "Active";
            if (!active && selectedId == user->UserId) { Ui::Warn("You cannot deactivate your own account."); return false; }
            Db::Exec("UPDATE users SET IsActive=@p0, FailedAttempts=0 WHERE UserID=@p1",
                gcnew array<Object^>{ active ? 1 : 0, selectedId });
            Audit::Log(user, "USER_STATUS", txtEmail->Text + " -> " + cboStatus->SelectedItem->ToString());
            Ui::Info("Account updated (failed-login counter cleared).");
            return true;
        }
    private:
        void btnReset_Click(Object^ sender, EventArgs^ e) {
            if (selectedId == 0) { Ui::Warn("Select a user in the table first."); return; }
            if (!Ui::Confirm("Reset the password for " + txtEmail->Text + "?")) return;
            try {
                String^ pwd = AccountService::ResetPassword(selectedId);
                Audit::Log(user, "PASSWORD_RESET", txtEmail->Text);
                Ui::Info("Temporary password for " + txtEmail->Text + ":\n\n" + pwd);
                ReloadSafe();
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }
    };
}
