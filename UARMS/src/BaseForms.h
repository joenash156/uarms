#pragma once
// ============================================================================
// BaseForms.h  -  reusable abstract forms (inheritance + polymorphism in the UI)
//
//   Form
//    +-- CrudForm   (abstract)  input card + data grid + Save/Update/Delete/Clear
//    |      +-- frmDepartment, frmProgramme, frmCourse, frmFees, ...
//    +-- ReportForm (abstract)  tool bar + data grid + summary line
//           +-- frmGrades, frmTranscript, frmGraduatingList, ...
// ============================================================================
#include "Ui.h"

namespace UARMS {

    // ------------------------------------------------------------------------
    /// Template-method base class. Derived forms only describe their fields and
    /// SQL; the base class builds the layout and runs the CRUD workflow.
    // ------------------------------------------------------------------------
    public ref class CrudForm abstract : public Form {
    protected:
        AuthUser^          user;
        int                selectedId;     // primary key of the record chosen in the grid
        Panel^             leftCard;
        Panel^             spacer;
        FlowLayoutPanel^   fields;
        FlowLayoutPanel^   buttons;
        Button^            btnSave;
        Button^            btnUpdate;
        Button^            btnDelete;
        Button^            btnClear;
        TextBox^           txtSearch;
        DataGridView^      grid;
        Label^             lblCount;

        CrudForm(String^ title, String^ subtitle, AuthUser^ u) {
            user = u;
            selectedId = 0;
            this->Text = title;
            this->BackColor = Ui::Back();
            this->Font = Ui::Fnt(9.5f, false);
            this->Padding = Ui::Pad(24, 16, 24, 20);
            BuildShell(title, subtitle);
        }

        // ---- the parts every concrete form must supply -------------------
        virtual void BuildFields() abstract;                   // add input controls
        virtual void ReloadGrid(String^ search) abstract;      // query + BindGrid()
        virtual void ClearFields() abstract;                   // reset the inputs
        virtual void FillFromRow(DataGridViewRow^ row) abstract;
        virtual bool DoSave() abstract;                        // true = success
        virtual bool DoUpdate() abstract;
        virtual bool DoDelete() abstract;

        /// Must be called at the end of every derived constructor.
        void Init() {
            BuildFields();
            ReloadSafe();
        }

        // ---- helpers for derived classes ---------------------------------
        TextBox^ AddText(String^ label) {
            fields->Controls->Add(Ui::FieldLabel(label));
            TextBox^ t = Ui::MakeTextBox(280);
            fields->Controls->Add(t);
            return t;
        }
        ComboBox^ AddCombo(String^ label, array<Object^>^ items) {
            fields->Controls->Add(Ui::FieldLabel(label));
            ComboBox^ c = Ui::MakeCombo(280);
            if (items != nullptr) c->Items->AddRange(items);
            fields->Controls->Add(c);
            return c;
        }
        DateTimePicker^ AddDate(String^ label) {
            fields->Controls->Add(Ui::FieldLabel(label));
            DateTimePicker^ d = Ui::MakeDate(280);
            fields->Controls->Add(d);
            return d;
        }
        Button^ AddExtraButton(String^ text) {
            Button^ b = Ui::MakeButton(text, false, 150);
            buttons->Controls->Add(b);
            buttons->Height += 44;
            return b;
        }
        void BindGrid(DataTable^ dt) {
            Ui::BindGrid(grid, dt);
            lblCount->Text = Convert::ToString(dt->Rows->Count) + " record(s)";
        }
        void HideEditor() {               // read-only view for students / audit style screens
            leftCard->Visible = false;
            spacer->Visible = false;
        }
        void ReloadSafe() {
            try { ReloadGrid(txtSearch->Text->Trim()); }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }
        void ClearForm() {
            selectedId = 0;
            ClearFields();
            grid->ClearSelection();
        }

    private:
        void BuildShell(String^ title, String^ subtitle) {
            // ----- right: search + grid -----
            Panel^ rightCard = Ui::Card();
            rightCard->Dock = DockStyle::Fill;
            rightCard->Padding = Ui::Pad(16);

            grid = gcnew DataGridView();
            Ui::StyleGrid(grid);
            grid->Dock = DockStyle::Fill;
            grid->CellClick += gcnew DataGridViewCellEventHandler(this, &CrudForm::grid_CellClick);

            Panel^ searchRow = gcnew Panel();
            searchRow->Dock = DockStyle::Top;
            searchRow->Height = 44;
            Label^ lblSearch = Ui::MakeLabel("Search", 9.5f, true, Ui::Muted());
            lblSearch->Location = Ui::Pt(0, 11);
            txtSearch = Ui::MakeTextBox(280);
            txtSearch->Location = Ui::Pt(64, 7);
            txtSearch->TextChanged += gcnew EventHandler(this, &CrudForm::txtSearch_TextChanged);
            lblCount = Ui::MakeLabel("", 9.0f, false, Ui::Muted());
            lblCount->AutoSize = false;
            lblCount->Width = 170;
            lblCount->Dock = DockStyle::Right;
            lblCount->TextAlign = ContentAlignment::MiddleRight;
            searchRow->Controls->Add(lblSearch);
            searchRow->Controls->Add(txtSearch);
            searchRow->Controls->Add(lblCount);

            rightCard->Controls->Add(grid);       // Fill first ...
            rightCard->Controls->Add(searchRow);  // ... then Top

            // ----- left: input card -----
            leftCard = Ui::Card();
            leftCard->Dock = DockStyle::Left;
            leftCard->Width = 340;
            leftCard->Padding = Ui::Pad(16);

            fields = gcnew FlowLayoutPanel();
            fields->Dock = DockStyle::Fill;
            fields->FlowDirection = FlowDirection::TopDown;
            fields->WrapContents = false;
            fields->AutoScroll = true;

            buttons = gcnew FlowLayoutPanel();
            buttons->Dock = DockStyle::Bottom;
            buttons->Height = 56;
            buttons->FlowDirection = FlowDirection::LeftToRight;
            buttons->WrapContents = true;
            buttons->Padding = Ui::Pad(0, 10, 0, 0);

            btnSave   = Ui::MakeButton("Save", true, 68);
            btnUpdate = Ui::MakeButton("Update", false, 72);
            btnDelete = Ui::MakeButton("Delete", false, 68);
            btnClear  = Ui::MakeButton("Clear", false, 64);
            btnSave->Click   += gcnew EventHandler(this, &CrudForm::btnSave_Click);
            btnUpdate->Click += gcnew EventHandler(this, &CrudForm::btnUpdate_Click);
            btnDelete->Click += gcnew EventHandler(this, &CrudForm::btnDelete_Click);
            btnClear->Click  += gcnew EventHandler(this, &CrudForm::btnClear_Click);
            buttons->Controls->Add(btnSave);
            buttons->Controls->Add(btnUpdate);
            buttons->Controls->Add(btnDelete);
            buttons->Controls->Add(btnClear);

            leftCard->Controls->Add(fields);
            leftCard->Controls->Add(buttons);

            spacer = gcnew Panel();
            spacer->Dock = DockStyle::Left;
            spacer->Width = 16;

            // ----- header -----
            Panel^ head = gcnew Panel();
            head->Dock = DockStyle::Top;
            head->Height = 66;
            Label^ t = Ui::MakeLabel(title, 17.0f, true, Ui::Ink());
            t->Location = Ui::Pt(0, 0);
            Label^ s = Ui::MakeLabel(subtitle, 9.5f, false, Ui::Muted());
            s->Location = Ui::Pt(2, 36);
            head->Controls->Add(t);
            head->Controls->Add(s);

            // Docking is evaluated last-added-first: Fill is added first, Top last.
            this->Controls->Add(rightCard);
            this->Controls->Add(spacer);
            this->Controls->Add(leftCard);
            this->Controls->Add(head);
        }

        void RunAction(int mode) {
            try {
                bool ok = false;
                if (mode == 0) {
                    ok = DoSave();
                }
                else {
                    if (selectedId == 0) { Ui::Warn("Select a record in the table first."); return; }
                    if (mode == 1) ok = DoUpdate();
                    else {
                        if (!Ui::Confirm("Delete the selected record permanently?")) return;
                        ok = DoDelete();
                    }
                }
                if (ok) { ClearForm(); ReloadSafe(); }
            }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }

        void btnSave_Click(Object^ sender, EventArgs^ e)   { RunAction(0); }
        void btnUpdate_Click(Object^ sender, EventArgs^ e) { RunAction(1); }
        void btnDelete_Click(Object^ sender, EventArgs^ e) { RunAction(2); }
        void btnClear_Click(Object^ sender, EventArgs^ e)  { ClearForm(); }
        void txtSearch_TextChanged(Object^ sender, EventArgs^ e) { ReloadSafe(); }

        void grid_CellClick(Object^ sender, DataGridViewCellEventArgs^ e) {
            if (e->RowIndex < 0) return;
            DataGridViewRow^ row = grid->Rows[e->RowIndex];
            selectedId = Convert::ToInt32(row->Cells["Id"]->Value);
            try { FillFromRow(row); }
            catch (Exception^ ex) { Ui::DbError(ex); }
        }
    };

    // ------------------------------------------------------------------------
    /// Base for read / process screens: header, tool bar, grid, summary line.
    // ------------------------------------------------------------------------
    public ref class ReportForm abstract : public Form {
    protected:
        AuthUser^        user;
        FlowLayoutPanel^ toolbar;
        DataGridView^    grid;
        Label^           summary;
        Panel^           card;

        ReportForm(String^ title, String^ subtitle, AuthUser^ u) {
            user = u;
            this->Text = title;
            this->BackColor = Ui::Back();
            this->Font = Ui::Fnt(9.5f, false);
            this->Padding = Ui::Pad(24, 16, 24, 20);

            card = Ui::Card();
            card->Dock = DockStyle::Fill;
            card->Padding = Ui::Pad(12);
            grid = gcnew DataGridView();
            Ui::StyleGrid(grid);
            grid->Dock = DockStyle::Fill;
            card->Controls->Add(grid);

            summary = Ui::MakeLabel("", 10.0f, true, Ui::Ink());
            summary->AutoSize = false;
            summary->Dock = DockStyle::Bottom;
            summary->Height = 36;
            summary->TextAlign = ContentAlignment::MiddleLeft;

            Panel^ gap = gcnew Panel();
            gap->Dock = DockStyle::Top;
            gap->Height = 12;

            toolbar = gcnew FlowLayoutPanel();
            toolbar->Dock = DockStyle::Top;
            toolbar->Height = 58;
            toolbar->BackColor = Color::White;
            toolbar->Padding = Ui::Pad(12, 6, 12, 6);
            toolbar->WrapContents = false;

            Panel^ head = gcnew Panel();
            head->Dock = DockStyle::Top;
            head->Height = 66;
            Label^ t = Ui::MakeLabel(title, 17.0f, true, Ui::Ink());
            t->Location = Ui::Pt(0, 0);
            Label^ s = Ui::MakeLabel(subtitle, 9.5f, false, Ui::Muted());
            s->Location = Ui::Pt(2, 36);
            head->Controls->Add(t);
            head->Controls->Add(s);

            this->Controls->Add(card);
            this->Controls->Add(summary);
            this->Controls->Add(gap);
            this->Controls->Add(toolbar);
            this->Controls->Add(head);
        }

        Label^ AddToolLabel(String^ text) {
            Label^ l = Ui::MakeLabel(text, 9.5f, true, Ui::Muted());
            l->AutoSize = false;
            System::Drawing::Size sz = TextRenderer::MeasureText(text, l->Font);
            l->Width = sz.Width + 6;
            l->Height = 30;
            l->TextAlign = ContentAlignment::MiddleLeft;
            l->Margin = Ui::Pad(6, 5, 2, 0);
            toolbar->Controls->Add(l);
            return l;
        }
        TextBox^ AddToolText(int w) {
            TextBox^ t = Ui::MakeTextBox(w);
            t->Margin = Ui::Pad(0, 7, 10, 0);
            toolbar->Controls->Add(t);
            return t;
        }
        ComboBox^ AddToolCombo(int w) {
            ComboBox^ c = Ui::MakeCombo(w);
            c->Margin = Ui::Pad(0, 7, 10, 0);
            toolbar->Controls->Add(c);
            return c;
        }
        Button^ AddToolButton(String^ text, bool primary) {
            Button^ b = Ui::MakeButton(text, primary, 130);
            b->Margin = Ui::Pad(4, 3, 6, 0);
            toolbar->Controls->Add(b);
            return b;
        }
    };
}
