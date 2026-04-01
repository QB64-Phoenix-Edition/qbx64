#include <cstring>
#include <sstream>

    class PrintStreamBase
    {
    public:
        PrintStreamBase() {}
        virtual ~PrintStreamBase() {}

        PrintStreamBase(const PrintStreamBase&) = delete;
        PrintStreamBase& operator=(const PrintStreamBase&) = delete;

        virtual void Write(const void* buf, size_t n) = 0;

        // DoCRLF is not the same as either '\r' nor '\n'.
        // Only on terminal, '\r' and '\n' both produce the same as DoCRLF().
        // In files, DoCRLF() produces '\r\n' whereas CHR$ produces individual bytes.
        virtual void DoCRLF() = 0;

        virtual unsigned GetXpos() const = 0;  // 0..n-1
        virtual unsigned GetXsize() const = 0; // n. 0 = infinite (files)
        virtual void SetXsize(unsigned) = 0; // WIDTH #n statement
    public:
        // SPC() actually produces space characters. It does not only move the cursor.
        void DoSPC(int count);
        void DoTAB(int newpos);
        void DoNextTAB();
    public:
        void WriteWithFitCheck(const void* buf, std::size_t n);
        void WriteWithFitCheck(const std::string& s) { WriteWithFitCheck(s.data(), s.size()); }
        void Write(const std::string& s) { Write(s.data(), s.size()); }

    private:
        bool CheckFit(int n_columns); // no const, it may print CRLF
    };
    struct PrintCRLFtag { };
