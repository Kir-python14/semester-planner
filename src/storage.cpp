#include "storage.hpp"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <sys/file.h>
#include <unistd.h>

namespace planner {
namespace {

namespace fs = std::filesystem;
constexpr std::string_view kHeader = "SEMESTER_PLANNER_V1";

class TemporaryFile final {
public:
    explicit TemporaryFile(const fs::path& data_path)
        : name_((data_path.parent_path() / ".semester-planner-XXXXXX.tmp").string()),
          file_(Open(name_), &std::fclose) {}

    ~TemporaryFile() {
        ::unlink(name_.c_str());
    }

    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;
    TemporaryFile(TemporaryFile&&) = delete;
    TemporaryFile& operator=(TemporaryFile&&) = delete;

    const std::string& Name() const {
        return name_;
    }

    void Write(std::string_view contents) {
        if (std::fwrite(contents.data(), 1, contents.size(), file_.get()) != contents.size()
            || std::fclose(file_.release()) != 0) {
            throw std::runtime_error("Не удалось записать расписание.");
        }
    }

private:
    static std::FILE* Open(std::string& name) {
        const int descriptor = ::mkstemps(name.data(), 4);
        if (descriptor == -1) {
            throw std::runtime_error("Не удалось создать временный файл для записи.");
        }
        std::FILE* file = ::fdopen(descriptor, "w");
        if (!file) {
            ::close(descriptor);
            ::unlink(name.c_str());
            throw std::runtime_error("Не удалось открыть временный файл для записи.");
        }
        return file;
    }

    std::string name_;
    std::unique_ptr<std::FILE, decltype(&std::fclose)> file_;
};

Event ParseEvent(const std::string& line) {
    Event event;
    int type{}, priority{};
    std::string date;
    std::istringstream row(line);
    if (!(row >> event.id >> date >> type >> priority >> std::ws)
        || row.peek() != '"' || !(row >> std::quoted(event.title))
        || !(row >> std::ws).eof()) {
        throw std::runtime_error("Неверный формат записи.");
    }

    const auto parsed_date = ParseDate(date);
    if (!parsed_date) {
        throw std::runtime_error("Некорректная дата.");
    }
    event.date = *parsed_date;
    event.type = static_cast<EventType>(type);
    event.priority = static_cast<Priority>(priority);
    Validate(event);
    return event;
}

}  // namespace

FileEventStorage::FileEventStorage(std::filesystem::path path)
    : path_(fs::weakly_canonical(path)), lock_(nullptr, &std::fclose) {
    if (path_.extension() == ".lock") {
        throw std::invalid_argument("Расширение .lock зарезервировано для файлов блокировки.");
    }
    lock_.reset(std::fopen((path_.string() + ".lock").c_str(), "ab"));
    if (!lock_) {
        throw std::runtime_error("Не удалось открыть файл блокировки: " + path_.string() + ".lock");
    }
    if (::flock(::fileno(lock_.get()), LOCK_EX | LOCK_NB) != 0) {
        if (errno == EWOULDBLOCK) {
            throw std::runtime_error("С этим файлом уже работает другой экземпляр планировщика.");
        }
        throw std::runtime_error("Не удалось заблокировать файл данных.");
    }
}

Schedule FileEventStorage::Load() const {
    Schedule schedule;
    const auto status = fs::status(path_);
    if (!fs::exists(status)) {
        return schedule;
    }
    if (!fs::is_regular_file(status)) {
        throw std::runtime_error("Путь расписания не указывает на обычный файл.");
    }
    std::ifstream input(path_);
    if (!input) {
        throw std::runtime_error("Не удалось прочитать файл: " + path_.string());
    }

    std::string line, signature;
    std::getline(input, line);
    std::istringstream header(line);
    if (!(header >> signature >> schedule.next_id) || signature != kHeader
        || schedule.next_id < 1 || !(header >> std::ws).eof()) {
        throw std::runtime_error("Неверный заголовок файла расписания.");
    }

    int last_id = 0;
    std::size_t line_number = 1;
    while (std::getline(input, line)) {
        ++line_number;
        try {
            Event event = ParseEvent(line);
            if (event.id <= last_id || event.id >= schedule.next_id) {
                throw std::runtime_error("Недопустимый ID.");
            }
            last_id = event.id;
            schedule.events.Add(std::move(event));
        } catch (const std::exception& error) {
            throw std::runtime_error("Строка " + std::to_string(line_number) + ": " + error.what());
        }
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Ошибка чтения файла расписания.");
    }
    return schedule;
}

void FileEventStorage::Save(const Schedule& schedule) const {
    std::ostringstream output;
    output.exceptions(std::ios::badbit | std::ios::failbit);
    output << kHeader << ' ' << schedule.next_id << '\n';
    for (const Event& event : schedule.events.Items()) {
        output << event.id << ' ' << FormatDate(event.date) << ' '
               << static_cast<int>(event.type) << ' ' << static_cast<int>(event.priority)
               << ' ' << std::quoted(event.title) << '\n';
    }
    TemporaryFile temporary(path_);
    temporary.Write(output.view());
    fs::rename(temporary.Name(), path_);
}

}  // namespace planner
