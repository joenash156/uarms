// ============================================================================
// mainProgram.cpp  -  entry point (Linker > Advanced > Entry Point = main)
// Shows the login window; on success opens the main window. "Sign out" in the
// main window returns here and shows the login window again.
// ============================================================================
#include "src/frmMain.h"

using namespace System;
using namespace System::Windows::Forms;

[STAThread]
int main(array<String^>^ args) {
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);

    bool again = true;
    while (again) {
        UARMS::frmLogin^ login = gcnew UARMS::frmLogin();
        if (login->ShowDialog() != System::Windows::Forms::DialogResult::OK)
            break;                                   // cancelled / exit
        UARMS::frmMain^ shell = gcnew UARMS::frmMain(login->User);
        Application::Run(shell);
        again = shell->LoggedOut;
    }
    return 0;
}
