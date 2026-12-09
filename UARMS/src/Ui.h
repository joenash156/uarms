#pragma once
// ============================================================================
// Ui.h  -  theme (colours/fonts), control factories and dialog helpers.
// All forms are built in code (no .resx / designer files) so the project
// compiles without the Visual Studio designer.
// ============================================================================
#include "Core.h"
using namespace System::Drawing;
using namespace System::Windows::Forms;
using namespace System::Collections::Generic;

namespace UARMS {

    public ref class Ui abstract sealed {
    public:
        // ---------- palette ----------
        static Color Accent()      { return Color::FromArgb(143, 29, 52); }
        static Color AccentHover() { return Color::FromArgb(118, 22, 42); }
        static Color Sidebar()     { return Color::FromArgb(27, 30, 40); }
        static Color Back()        { return Color::FromArgb(243, 244, 247); }
        static Color Ink()         { return Color::FromArgb(33, 37, 41); }
        static Color Muted()       { return Color::FromArgb(108, 117, 125); }
        static Color Line()        { return Color::FromArgb(222, 226, 230); }
        static Color Green()       { return Color::FromArgb(40, 167, 105); }
        static Color Blue()        { return Color::FromArgb(52, 120, 220); }
        static Color Amber()       { return Color::FromArgb(236, 160, 40); }

        // ---------- tiny geometry helpers (avoid name clashes inside Form subclasses) ----------
        static System::Drawing::Font^ Fnt(float size, bool bold) {
            return gcnew System::Drawing::Font("Segoe UI", size, bold ? FontStyle::Bold : FontStyle::Regular);
        }
        static System::Drawing::Size  Sz(int w, int h) { return System::Drawing::Size(w, h); }
        static System::Drawing::Point Pt(int x, int y) { return System::Drawing::Point(x, y); }
        static System::Windows::Forms::Padding Pad(int l, int t, int r, int b) {
            return System::Windows::Forms::Padding(l, t, r, b);
        }
        static System::Windows::Forms::Padding Pad(int all) {
            return System::Windows::Forms::Padding(all);
        }

        // ---------- control factories ----------
        static Panel^ Card() {
            Panel^ p = gcnew Panel();
            p->BackColor = Color::White;
            return p;
        }

        static Label^ MakeLabel(String^ text, float size, bool bold, Color color) {
            Label^ l = gcnew Label();
            l->Text = text;
            l->AutoSize = true;
            l->Font = Fnt(size, bold);
            l->ForeColor = color;
            l->BackColor = Color::Transparent;
            return l;
        }

        static Label^ FieldLabel(String^ text) {
            Label^ l = MakeLabel(text, 8.5f, true, Muted());
            l->Margin = Pad(0, 10, 0, 3);
            return l;
        }

        static TextBox^ MakeTextBox(int w) {
            TextBox^ t = gcnew TextBox();
            t->Width = w;
            t->Font = Fnt(10.0f, false);
            t->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
            t->Margin = Pad(0, 0, 0, 2);
            return t;
        }

        static void ApplyIcon(Form^ f) {
            try {
                f->Icon = System::Drawing::Icon::ExtractAssociatedIcon(Application::ExecutablePath);
            }
            catch (Exception^) {}
        }

        static ComboBox^ MakeCombo(int w) {
            ComboBox^ c = gcnew ComboBox();
            c->Width = w;
            c->Font = Fnt(10.0f, false);
            c->DropDownStyle = ComboBoxStyle::DropDownList;
            c->FlatStyle = FlatStyle::Flat;
            c->Margin = Pad(0, 0, 0, 2);
            return c;
        }

        static DateTimePicker^ MakeDate(int w) {
            DateTimePicker^ d = gcnew DateTimePicker();
            d->Width = w;
            d->Font = Fnt(10.0f, false);
            d->Format = DateTimePickerFormat::Short;
            d->Margin = Pad(0, 0, 0, 2);
            return d;
        }

        static Button^ MakeButton(String^ text, bool primary, int w) {
            Button^ b = gcnew Button();
            b->Text = text;
            b->Width = w;
            b->Height = 36;
            b->FlatStyle = FlatStyle::Flat;
            b->FlatAppearance->BorderSize = primary ? 0 : 1;
            b->FlatAppearance->BorderColor = Line();
            b->FlatAppearance->MouseOverBackColor = primary ? AccentHover() : Color::FromArgb(238, 240, 244);
            b->BackColor = primary ? Accent() : Color::White;
            b->ForeColor = primary ? Color::White : Ink();
            b->Font = Fnt(9.5f, true);
            b->Cursor = Cursors::Hand;
            b->Margin = Pad(0, 0, 6, 6);
            return b;
        }

        static void StyleGrid(DataGridView^ g) {
            g->BackgroundColor = Color::White;
            g->BorderStyle = System::Windows::Forms::BorderStyle::None;
            g->EnableHeadersVisualStyles = false;
            g->ColumnHeadersDefaultCellStyle->BackColor = Color::FromArgb(248, 249, 250);
            g->ColumnHeadersDefaultCellStyle->ForeColor = Muted();
            g->ColumnHeadersDefaultCellStyle->Font = Fnt(9.0f, true);
            g->ColumnHeadersDefaultCellStyle->SelectionBackColor = Color::FromArgb(248, 249, 250);
            g->ColumnHeadersBorderStyle = DataGridViewHeaderBorderStyle::Single;
            g->ColumnHeadersHeightSizeMode = DataGridViewColumnHeadersHeightSizeMode::DisableResizing;
            g->ColumnHeadersHeight = 38;
            g->RowHeadersVisible = false;
            g->AllowUserToAddRows = false;
            g->AllowUserToDeleteRows = false;
            g->AllowUserToResizeRows = false;
            g->ReadOnly = true;
            g->MultiSelect = false;
            g->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
            g->CellBorderStyle = DataGridViewCellBorderStyle::SingleHorizontal;
            g->GridColor = Line();
            g->Font = Fnt(9.5f, false);
            g->DefaultCellStyle->ForeColor = Ink();
            g->DefaultCellStyle->SelectionBackColor = Color::FromArgb(250, 232, 236);
            g->DefaultCellStyle->SelectionForeColor = Ink();
            g->DefaultCellStyle->Padding = Pad(6, 0, 6, 0);
            g->RowTemplate->Height = 34;
            g->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
        }

        /// Binds a table; hides "Id" and "_xxx" helper columns and turns CamelCase into headers.
        static void BindGrid(DataGridView^ g, DataTable^ dt) {
            g->DataSource = dt;
            for each (DataGridViewColumn^ c in g->Columns) {
                if (c->Name->Equals("Id") || c->Name->StartsWith("_")) c->Visible = false;
                else c->HeaderText = Prettify(c->Name);
            }
            g->ClearSelection();
        }

        static String^ Prettify(String^ s) {
            StringBuilder^ sb = gcnew StringBuilder();
            for (int i = 0; i < s->Length; i++) {
                wchar_t ch = s[i];
                if (i > 0 && Char::IsUpper(ch) && Char::IsLower(s[i - 1])) sb->Append(' ');
                sb->Append(ch);
            }
            return sb->ToString();
        }

        // ---------- value helpers ----------
        static String^ Str(Object^ o) {
            if (o == nullptr || Convert::IsDBNull(o)) return "";
            return o->ToString();
        }

        static String^ Money(Object^ o) {
            if (o == nullptr || Convert::IsDBNull(o)) return "0.00";
            Decimal d = Convert::ToDecimal(o);
            return d.ToString("N2");
        }

        static String^ ScalarStr(String^ sql, array<Object^>^ args) {
            return Str(Db::Scalar(sql, args));
        }

        /// Academic year that contains today's date (the year starts in August).
        static String^ CurrentAcademicYear() {
            DateTime now = DateTime::Now;
            int y = (now.Month >= 8) ? now.Year : now.Year - 1;
            return String::Format("{0}/{1}", y, y + 1);
        }

        static bool IsAcademicYear(String^ s) {
            return System::Text::RegularExpressions::Regex::IsMatch(s, "^[0-9]{4}/[0-9]{4}$");
        }

        // ---------- combo boxes ----------
        /// DataTable must have columns Id and Name.
        static void LoadCombo(ComboBox^ c, DataTable^ dt) {
            c->DisplayMember = "Name";
            c->ValueMember = "Id";
            c->DataSource = dt;
            c->SelectedIndex = -1;
        }

        static int SelectedId(ComboBox^ c) {
            if (c->SelectedIndex < 0) return 0;
            DataRowView^ v = dynamic_cast<DataRowView^>(c->SelectedItem);
            if (v == nullptr) return 0;
            return Convert::ToInt32(v->Row[c->ValueMember]);
        }

        static void SelectById(ComboBox^ c, int id) {
            DataTable^ dt = dynamic_cast<DataTable^>(c->DataSource);
            if (dt == nullptr) return;
            for (int i = 0; i < dt->Rows->Count; i++) {
                if (Convert::ToInt32(Db::Row(dt, i)[c->ValueMember]) == id) { c->SelectedIndex = i; return; }
            }
            c->SelectedIndex = -1;
        }

        static int StudentIdByNumber(String^ number) {
            Object^ o = Db::Scalar("SELECT PersonID FROM student WHERE StudentNumber = @p0",
                gcnew array<Object^>{ number->Trim() });
            if (o == nullptr || Convert::IsDBNull(o)) return 0;
            return Convert::ToInt32(o);
        }

        // ---------- message boxes ----------
        static void Info(String^ msg)  { MessageBox::Show(msg, "UARMS", MessageBoxButtons::OK, MessageBoxIcon::Information); }
        static void Warn(String^ msg)  { MessageBox::Show(msg, "UARMS", MessageBoxButtons::OK, MessageBoxIcon::Warning); }
        static void Error(String^ msg) { MessageBox::Show(msg, "UARMS", MessageBoxButtons::OK, MessageBoxIcon::Error); }
        static bool Confirm(String^ msg) {
            return MessageBox::Show(msg, "UARMS", MessageBoxButtons::YesNo, MessageBoxIcon::Question)
                == System::Windows::Forms::DialogResult::Yes;
        }

        /// Translates database errors into messages a registrar can act on.
        static void DbError(Exception^ ex) {
            String^ msg = ex->Message;
            MySqlException^ m = dynamic_cast<MySqlException^>(ex);
            if (m != nullptr) {
                switch (m->Number) {
                case 1451:
                    msg = "This record is still in use (for example a course with registered students, or a student with "
                          "grades or fees) and cannot be deleted.";
                    break;
                case 1452: msg = "The related record you selected does not exist."; break;
                case 1062: msg = "A record with the same unique value (name, code, e-mail or number) already exists."; break;
                case 3819: case 4025: msg = "A value is outside the allowed range (check credits, scores and amounts)."; break;
                case 1045: msg = "Database login failed. Check DbUser / DbPassword in src/Core.h."; break;
                case 1049: msg = "Database 'uarms' was not found. Run Database/UARMS_Database.sql first."; break;
                default:
                    msg = "Database error: " + ex->Message;
                    break;
                }
            }
            else if (ex->Message->IndexOf("Unable to connect") >= 0 || ex->Message->IndexOf("Connection Timeout") >= 0) {
                msg = "Cannot reach the MySQL server on localhost:3306. Start MySQL in XAMPP and try again.\n\n" + ex->Message;
            }
            MessageBox::Show(msg, "UARMS", MessageBoxButtons::OK, MessageBoxIcon::Warning);
        }

        // ---------- export ----------
        static String^ CsvCell(String^ s) {
            return "\"" + s->Replace("\"", "\"\"") + "\"";
        }

        static void ExportGridCsv(DataGridView^ g, String^ defaultName) {
            if (g->Rows->Count == 0) { Warn("There is nothing to export."); return; }
            SaveFileDialog^ dlg = gcnew SaveFileDialog();
            dlg->Filter = "CSV file (*.csv)|*.csv";
            dlg->FileName = defaultName;
            if (dlg->ShowDialog() != System::Windows::Forms::DialogResult::OK) return;

            StringBuilder^ sb = gcnew StringBuilder();
            List<String^>^ parts = gcnew List<String^>();
            for each (DataGridViewColumn^ c in g->Columns)
                if (c->Visible) parts->Add(CsvCell(c->HeaderText));
            sb->AppendLine(String::Join(",", parts->ToArray()));
            for each (DataGridViewRow^ r in g->Rows) {
                parts->Clear();
                for each (DataGridViewColumn^ c in g->Columns)
                    if (c->Visible) parts->Add(CsvCell(Str(r->Cells[c->Index]->Value)));
                sb->AppendLine(String::Join(",", parts->ToArray()));
            }
            System::IO::File::WriteAllText(dlg->FileName, sb->ToString(), Encoding::UTF8);
            Info("Exported to " + dlg->FileName);
        }
    };
}
