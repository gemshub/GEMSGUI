#include "run_loglevel.h"

#include <array>
#include <functional>
#include <map>
#include <QFile>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <spdlog/spdlog.h>
#include <GEMS3K/jsonconfig.h>

#include "v_module.h"

namespace RunLogLevel {

namespace {

QJsonObject readConfig(bool* ok = nullptr);

const std::array<const char*, 2> keys = { "level_equilibrium", "level_process" };
const std::array<const char*, 8> gems3k_loggers =
    { "gems3k", "ipm", "ipmlog", "tnode", "kinmet", "solmod", "thermofun", "chemicalfun" };

std::array<std::string, 2> levels = { "default", "default" };
std::map<std::string, spdlog::level::level_enum> baseline;
const std::array<const char*, 2> data_loggers = { "thermofun", "chemicalfun" };
bool data_warnings = false;

// Sets the level of the thermodynamic data loggers: warnings or only errors
void applyDataWarnings()
{
    for(const auto* name : data_loggers) {
        if(auto logger = spdlog::get(name)) {
            logger->set_level(data_warnings ? spdlog::level::warn : spdlog::level::err);
        }
        baseline[name] = data_warnings ? spdlog::level::warn : spdlog::level::err;
    }
}

// Writes the log section back to the settings file; false if the file cannot be read or written
bool saveLogSection(const std::function<void(QJsonObject&)>& change)
{
    // do not replace a settings file that exists but cannot be read: its other settings would be lost
    bool read_ok = true;
    auto root = readConfig(&read_ok);
    if(!read_ok) {
        gui_logger->warn("Unable to read {}; the setting is applied but not saved", GemsSettings::settings_file_name);
        return false;
    }
    auto log_section = root.value("log").toObject();
    change(log_section);
    root["log"] = log_section;

    QSaveFile file(QString::fromStdString(GemsSettings::settings_file_name));
    if(!file.open(QIODevice::WriteOnly) ||
       file.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) < 0 || !file.commit()) {
        gui_logger->warn("Unable to save the log settings to {}", GemsSettings::settings_file_name);
        return false;
    }
    return true;
}

// Reads the settings file; ok is false when the file exists but cannot be read as a JSON object
QJsonObject readConfig(bool* ok)
{
    if(ok) {
        *ok = true;
    }
    QFile file(QString::fromStdString(GemsSettings::settings_file_name));
    if(!file.exists()) {
        return {};
    }
    QJsonParseError err;
    QJsonDocument doc;
    if(file.open(QIODevice::ReadOnly)) {
        doc = QJsonDocument::fromJson(file.readAll(), &err);
    }
    if(!file.isOpen() || err.error != QJsonParseError::NoError || !doc.isObject()) {
        if(ok) {
            *ok = false;
        }
        return {};
    }
    return doc.object();
}

// "default" or a spdlog level name, including the short names "warn" and "err" that the menu saves;
// spdlog::level::from_str maps anything else to "off"
bool valid(const std::string& name)
{
    if(name == "default") {
        return true;
    }
    static const std::array<const char*, 9> names = {"trace", "debug", "info", "warning", "warn", "error", "err", "critical", "off"};
    for(const auto* lname : names) {
        if(name == lname) {
            return true;
        }
    }
    return false;
}

} // namespace

void init()
{
    auto log_section = readConfig().value("log").toObject();
    for(size_t ii = 0; ii < keys.size(); ++ii) {
        auto name = log_section.value(keys[ii]).toString("default").toStdString();
        levels[ii] = valid(name) ? name : "default";
    }
    baseline.clear();
    for(const auto* name : gems3k_loggers) {
        if(auto logger = spdlog::get(name)) {
            baseline[name] = logger->level();
        }
    }
    auto data_level = log_section.value("module_level").toObject().value("thermofun").toString("err").toStdString();
    data_warnings = valid(data_level) && data_level != "default" &&
                    spdlog::level::from_str(data_level) <= spdlog::level::warn;
    applyDataWarnings();
}

std::string level(Mode mode)
{
    return levels[mode];
}

void apply(Mode mode)
{
    const auto& name = levels[mode];
    if(name != "default") {
        gemsSettings().gems3k_update_log_level(static_cast<size_t>(spdlog::level::from_str(name)));
        applyDataWarnings();
        return;
    }
    for(const auto& [lname, lev] : baseline) {
        if(auto logger = spdlog::get(lname)) {
            logger->set_level(lev);
        }
    }
}

bool setLevel(Mode mode, const std::string& name)
{
    levels[mode] = name;
    apply(mode);
    return saveLogSection([&](QJsonObject& log_section) {
        log_section[keys[mode]] = QString::fromStdString(name);
    });
}

bool dataWarnings()
{
    return data_warnings;
}

bool setDataWarnings(bool on)
{
    data_warnings = on;
    applyDataWarnings();
    return saveLogSection([&](QJsonObject& log_section) {
        auto module_level = log_section.value("module_level").toObject();
        for(const auto* name : data_loggers) {
            module_level[name] = on ? "warn" : "err";
        }
        log_section["module_level"] = module_level;
    });
}

} // namespace RunLogLevel
