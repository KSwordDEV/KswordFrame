#ifndef KSWORD_HEAD_FILE
#define KSWORD_HEAD_FILE

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <memory>
#include <ostream>
#include <sstream>
#include <string>

#ifdef GetUserName
#undef GetUserName
#endif

std::string GetUserName();
std::string GetHostName();
bool IsAdmin();
std::string GetSelfPath();

enum class KLogLevel {
    Info,
    Warn,
    Error
};

class KLogStream {
public:
    using OStreamManipulator = std::ostream& (*)(std::ostream&);
    using IOSManipulator = std::ios& (*)(std::ios&);
    using IOSBaseManipulator = std::ios_base& (*)(std::ios_base&);

    explicit KLogStream(KLogLevel level);

    template <typename T>
    KLogStream& operator<<(const T& value) {
        BeginLine();
        CurrentBuffer() << value;
        return *this;
    }

    KLogStream& operator<<(OStreamManipulator manipulator);
    KLogStream& operator<<(IOSManipulator manipulator);
    KLogStream& operator<<(IOSBaseManipulator manipulator);

private:
    void BeginLine();
    std::ostringstream& CurrentBuffer();
    void FlushLine();
    void EmitLine(const std::string& line) const;

    KLogLevel level_;
};

extern KLogStream info;
extern KLogStream warn;
extern KLogStream err;

#endif
