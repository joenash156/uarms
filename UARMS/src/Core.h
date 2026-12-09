#pragma once
// ============================================================================
// Core.h  -  configuration, database access, security and audit trail
// ============================================================================
using namespace System;
using namespace System::Data;
using namespace System::Text;
using namespace System::Security::Cryptography;
using namespace MySql::Data::MySqlClient;

namespace UARMS {

    /// Database settings. Change here if your MySQL credentials differ.
    public ref class Config abstract sealed {
    public:
        literal String^ Host       = "localhost";
        literal int     Port       = 3306;
        literal String^ DbUser     = "root";
        literal String^ DbPassword = "1234";
        literal String^ DbName     = "uarms";
        literal int     MaxFailedLogins = 5;

        static String^ ConnectionString() {
            return String::Format(
                "server={0};port={1};user id={2};password={3};database={4};charset=utf8;Connection Timeout=10;SslMode=Disabled;",
                Host, Port, DbUser, DbPassword, DbName);
        }
    };

    /// User roles (stored as integers in users.Role).
    public enum class RoleType { Admin = 1, Faculty = 2, Student = 3 };

    /// The authenticated user, passed from form to form (role based access control).
    public ref class AuthUser {
    public:
        property int      UserId;
        property int      PersonId;
        property String^  FirstName;
        property String^  LastName;
        property String^  Email;
        property RoleType Role;
        property String^  FullName   { String^ get() { return FirstName + " " + LastName; } }
        property bool     IsAdmin    { bool get() { return Role == RoleType::Admin; } }
        property bool     IsFaculty  { bool get() { return Role == RoleType::Faculty; } }
        property bool     IsStudent  { bool get() { return Role == RoleType::Student; } }
        property String^  RoleName   {
            String^ get() {
                if (Role == RoleType::Admin) return "Administrator";
                if (Role == RoleType::Faculty) return "Faculty";
                return "Student";
            }
        }
    };

    /// Thin ADO.NET wrapper. Every query is parameterised (@p0, @p1 ...) which
    /// prevents SQL injection.
    public ref class Db abstract sealed {
    public:
        static MySqlConnection^ Open() {
            MySqlConnection^ c = gcnew MySqlConnection(Config::ConnectionString());
            c->Open();
            return c;
        }

        static void Bind(MySqlCommand^ cmd, array<Object^>^ args) {
            if (args == nullptr) return;
            for (int i = 0; i < args->Length; i++) {
                Object^ v = args[i];
                if (v == nullptr) v = DBNull::Value;
                cmd->Parameters->AddWithValue("@p" + Convert::ToString(i), v);
            }
        }

        /// Safe row access by position (avoids the DataRowCollection indexer).
        static DataRow^ Row(DataTable^ dt, int index) {
            array<DataRow^>^ all = dt->Select();
            return all[index];
        }

        static DataTable^ Query(String^ sql) { return Query(sql, nullptr); }

        static DataTable^ Query(String^ sql, array<Object^>^ args) {
            DataTable^ dt = gcnew DataTable();
            MySqlConnection^ c = Open();
            try {
                MySqlCommand^ cmd = gcnew MySqlCommand(sql, c);
                Bind(cmd, args);
                MySqlDataAdapter^ da = gcnew MySqlDataAdapter(cmd);
                da->Fill(dt);
            }
            finally {
                c->Close();
            }
            return dt;
        }

        static Object^ Scalar(String^ sql, array<Object^>^ args) {
            MySqlConnection^ c = Open();
            try {
                MySqlCommand^ cmd = gcnew MySqlCommand(sql, c);
                Bind(cmd, args);
                return cmd->ExecuteScalar();
            }
            finally {
                c->Close();
            }
        }

        static int Exec(String^ sql) { return Exec(sql, nullptr); }

        static int Exec(String^ sql, array<Object^>^ args) {
            MySqlConnection^ c = Open();
            try {
                MySqlCommand^ cmd = gcnew MySqlCommand(sql, c);
                Bind(cmd, args);
                return cmd->ExecuteNonQuery();
            }
            finally {
                c->Close();
            }
        }
    };

    /// Runs several statements atomically (all succeed or none are saved).
    public ref class DbTransaction {
    private:
        MySqlConnection^  conn;
        MySqlTransaction^ tx;
    public:
        DbTransaction() {
            conn = Db::Open();
            tx = conn->BeginTransaction();
        }
        /// Executes a statement and returns the auto-increment id it generated.
        long long Exec(String^ sql, array<Object^>^ args) {
            MySqlCommand^ cmd = gcnew MySqlCommand(sql, conn, tx);
            Db::Bind(cmd, args);
            cmd->ExecuteNonQuery();
            return cmd->LastInsertedId;
        }
        void Commit() { tx->Commit(); conn->Close(); }
        void Rollback() {
            try { tx->Rollback(); } catch (Exception^) { }
            conn->Close();
        }
    };

    /// Salted SHA-256 password hashing (passwords are never stored in clear text).
    public ref class PasswordHasher abstract sealed {
    public:
        static String^ NewSalt() {
            array<Byte>^ b = gcnew array<Byte>(16);
            RandomNumberGenerator^ rng = RandomNumberGenerator::Create();
            rng->GetBytes(b);
            return BitConverter::ToString(b)->Replace("-", "")->ToLower();
        }
        static String^ Hash(String^ salt, String^ password) {
            SHA256^ sha = SHA256::Create();
            array<Byte>^ bytes = sha->ComputeHash(Encoding::UTF8->GetBytes(salt + password));
            StringBuilder^ sb = gcnew StringBuilder();
            for (int i = 0; i < bytes->Length; i++)
                sb->Append(bytes[i].ToString("x2"));
            return sb->ToString();
        }
        static bool IsStrong(String^ pwd) {
            return pwd != nullptr &&
                System::Text::RegularExpressions::Regex::IsMatch(pwd, "^(?=.*[A-Za-z])(?=.*[0-9]).{8,}$");
        }
    };

    /// Audit trail: who did what, and when. Failures here never break the app.
    public ref class Audit abstract sealed {
    public:
        static void Write(int userId, String^ action, String^ details) {
            try {
                Object^ uid = nullptr;                 // NULL when no user (e.g. failed login)
                if (userId > 0) uid = userId;
                Db::Exec("INSERT INTO audit_log(UserID, Action, Details) VALUES (@p0, @p1, @p2)",
                    gcnew array<Object^>{ uid, action, details });
            }
            catch (Exception^) { }
        }
        static void Log(AuthUser^ u, String^ action, String^ details) {
            Write(u == nullptr ? 0 : u->UserId, action, details);
        }
    };

    /// Authentication, lock-out and password management.
    public ref class AuthService abstract sealed {
    public:
        /// Returns the user, or nullptr with a message in `error`.
        static AuthUser^ Login(String^ email, String^ password, String^% error) {
            error = nullptr;
            DataTable^ dt = Db::Query(
                "SELECT u.UserID, u.PersonID, u.PasswordHash, u.Salt, u.Role, u.IsActive, u.FailedAttempts, "
                "p.FirstName, p.LastName, p.Email FROM users u JOIN person p ON p.PersonID = u.PersonID "
                "WHERE p.Email = @p0", gcnew array<Object^>{ email });

            if (dt->Rows->Count == 0) { error = "Invalid email or password."; return nullptr; }
            DataRow^ r = Db::Row(dt, 0);
            int uid = Convert::ToInt32(r["UserID"]);

            if (Convert::ToInt32(r["IsActive"]) == 0) {
                error = "This account is deactivated. Contact the administrator.";
                return nullptr;
            }
            if (Convert::ToInt32(r["FailedAttempts"]) >= Config::MaxFailedLogins) {
                error = "Account locked after too many failed attempts. Contact the administrator.";
                return nullptr;
            }

            String^ expected = Convert::ToString(r["PasswordHash"]);
            String^ actual = PasswordHasher::Hash(Convert::ToString(r["Salt"]), password);
            if (!String::Equals(expected, actual, StringComparison::Ordinal)) {
                Db::Exec("UPDATE users SET FailedAttempts = FailedAttempts + 1 WHERE UserID = @p0",
                    gcnew array<Object^>{ uid });
                Audit::Write(uid, "LOGIN_FAILED", email);
                error = "Invalid email or password.";
                return nullptr;
            }

            Db::Exec("UPDATE users SET FailedAttempts = 0, LastLogin = NOW() WHERE UserID = @p0",
                gcnew array<Object^>{ uid });

            AuthUser^ u = gcnew AuthUser();
            u->UserId = uid;
            u->PersonId = Convert::ToInt32(r["PersonID"]);
            u->FirstName = Convert::ToString(r["FirstName"]);
            u->LastName = Convert::ToString(r["LastName"]);
            u->Email = Convert::ToString(r["Email"]);
            u->Role = static_cast<RoleType>(Convert::ToInt32(r["Role"]));
            Audit::Write(uid, "LOGIN", email);
            return u;
        }

        /// Returns nullptr on success, otherwise the reason it failed.
        static String^ ChangePassword(int userId, String^ oldPwd, String^ newPwd) {
            DataTable^ dt = Db::Query("SELECT PasswordHash, Salt FROM users WHERE UserID = @p0",
                gcnew array<Object^>{ userId });
            if (dt->Rows->Count == 0) return "Account not found.";
            String^ expected = Convert::ToString(Db::Row(dt, 0)["PasswordHash"]);
            String^ actual = PasswordHasher::Hash(Convert::ToString(Db::Row(dt, 0)["Salt"]), oldPwd);
            if (!String::Equals(expected, actual, StringComparison::Ordinal))
                return "The current password is incorrect.";
            if (!PasswordHasher::IsStrong(newPwd))
                return "The new password must be at least 8 characters and contain letters and numbers.";
            String^ salt = PasswordHasher::NewSalt();
            Db::Exec("UPDATE users SET PasswordHash = @p0, Salt = @p1 WHERE UserID = @p2",
                gcnew array<Object^>{ PasswordHasher::Hash(salt, newPwd), salt, userId });
            Audit::Write(userId, "PASSWORD_CHANGED", "");
            return nullptr;
        }
    };
}
