#pragma once
// ============================================================================
// Models.h  -  domain classes (OOP core of the project)
//
//   IValidatable  (interface)
//        ^
//      Person  (abstract base class)
//        ^---------------^----------------^
//     Student          Faculty        AdminStaff
//
// Demonstrates: abstraction, inheritance, polymorphism (virtual/override),
// encapsulation (properties) and interface implementation.
// ============================================================================
#include "Core.h"
using namespace System::Text::RegularExpressions;

namespace UARMS {

    /// Anything that can check its own data before it is saved.
    public interface class IValidatable {
        /// Returns nullptr when valid, otherwise a message describing the problem.
        String^ Validate();
    };

    /// Blue-print shared by every person in the university
    /// (fields come from the Admission and Academic Staff application forms).
    public ref class Person abstract : public IValidatable {
    public:
        property int      Id;
        property String^  FirstName;
        property String^  LastName;
        property String^  OtherNames;
        property String^  Gender;
        property DateTime DateOfBirth;
        property String^  Nationality;
        property String^  Email;
        property String^  Phone;
        property String^  Address;

        Person() {
            Id = 0; FirstName = ""; LastName = ""; OtherNames = ""; Gender = "Male";
            DateOfBirth = DateTime(2000, 1, 1);
            Nationality = ""; Email = ""; Phone = ""; Address = "";
        }

        property String^ FullName { String^ get() { return FirstName + " " + LastName; } }

        // ---- abstract members: every concrete person type must answer these ----
        virtual RoleType GetRole() abstract;
        virtual String^  GetRoleName() abstract;
        virtual String^  GetIdentifier() abstract;   // student number / staff number

        /// Common validation; derived classes extend it.
        virtual String^ Validate() {
            if (String::IsNullOrWhiteSpace(FirstName)) return "First name is required.";
            if (String::IsNullOrWhiteSpace(LastName))  return "Last name is required.";
            if (String::IsNullOrWhiteSpace(Gender))    return "Select a gender.";
            if (DateOfBirth > DateTime::Today.AddYears(-15)) return "Date of birth is not valid for a university record.";
            if (String::IsNullOrWhiteSpace(Email) ||
                !Regex::IsMatch(Email, "^[^@\\s]+@[^@\\s]+\\.[^@\\s]+$"))
                return "Enter a valid e-mail address.";
            if (!String::IsNullOrWhiteSpace(Phone) && !Regex::IsMatch(Phone, "^[0-9+ ()-]{7,20}$"))
                return "Enter a valid phone number.";
            return nullptr;
        }

        virtual String^ ToString() override {
            return GetRoleName() + " " + GetIdentifier() + " - " + FullName;
        }
    };

    public ref class Student : public Person {
    public:
        property String^ StudentNumber;
        property int     ProgrammeId;
        property int     EntryYear;
        property int     CurrentLevel;
        property String^ Status;
        property String^ GuardianName;
        property String^ GuardianPhone;
        property String^ PreviousSchool;

        Student() {
            StudentNumber = ""; ProgrammeId = 0; EntryYear = DateTime::Now.Year; CurrentLevel = 100;
            Status = "Active"; GuardianName = ""; GuardianPhone = ""; PreviousSchool = "";
        }
        virtual RoleType GetRole() override { return RoleType::Student; }
        virtual String^  GetRoleName() override { return "Student"; }
        virtual String^  GetIdentifier() override { return StudentNumber; }

        virtual String^ Validate() override {
            String^ e = Person::Validate();
            if (e != nullptr) return e;
            if (ProgrammeId <= 0) return "Select the programme the student is admitted to.";
            if (EntryYear < 1990 || EntryYear > DateTime::Now.Year + 1) return "Year of entry is not valid.";
            if (CurrentLevel < 100 || CurrentLevel > 700) return "Select the current level.";
            if (String::IsNullOrWhiteSpace(GuardianName)) return "Guardian / next-of-kin name is required.";
            return nullptr;
        }
    };

    public ref class Faculty : public Person {
    public:
        property String^  StaffNumber;
        property int      DepartmentId;
        property String^  AcademicRank;
        property String^  Qualification;
        property String^  Specialization;
        property DateTime HireDate;

        Faculty() {
            StaffNumber = ""; DepartmentId = 0; AcademicRank = "Lecturer";
            Qualification = ""; Specialization = ""; HireDate = DateTime::Today;
        }
        virtual RoleType GetRole() override { return RoleType::Faculty; }
        virtual String^  GetRoleName() override { return "Faculty"; }
        virtual String^  GetIdentifier() override { return StaffNumber; }

        virtual String^ Validate() override {
            String^ e = Person::Validate();
            if (e != nullptr) return e;
            if (DepartmentId <= 0) return "Select the department.";
            if (String::IsNullOrWhiteSpace(AcademicRank)) return "Select the academic rank.";
            if (String::IsNullOrWhiteSpace(Qualification)) return "Highest qualification is required.";
            return nullptr;
        }
    };

    public ref class AdminStaff : public Person {
    public:
        property String^ StaffNumber;
        property String^ Position;
        property String^ Office;

        AdminStaff() { StaffNumber = ""; Position = ""; Office = ""; }
        virtual RoleType GetRole() override { return RoleType::Admin; }
        virtual String^  GetRoleName() override { return "Admin"; }
        virtual String^  GetIdentifier() override { return StaffNumber; }

        virtual String^ Validate() override {
            String^ e = Person::Validate();
            if (e != nullptr) return e;
            if (String::IsNullOrWhiteSpace(Position)) return "Position is required.";
            return nullptr;
        }
    };
}
