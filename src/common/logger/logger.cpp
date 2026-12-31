module;
#include "imgui.h"
#include "common/settings.hpp"

#include <spdlog/async.h>
#include <spdlog/spdlog.h>
#include <spdlog/async_logger.h>
#include <spdlog/sinks/base_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <deque>
#include <filesystem>
#include <spdlog/sinks/basic_file_sink.h>
module common.logger;

namespace {

auto get_log_level_from_string(const std::string& level) -> spdlog::level::level_enum {
    static const std::unordered_map<std::string, spdlog::level::level_enum> level_map = {
        {"trace", spdlog::level::trace}, {"debug", spdlog::level::debug},
        {"info", spdlog::level::info},   {"warn", spdlog::level::warn},
        {"error", spdlog::level::err},   {"critical", spdlog::level::critical},
        {"off", spdlog::level::off}};

    auto it = level_map.find(level);
    if (it != level_map.end()) {
        return it->second;
    }

    throw std::invalid_argument("Invalid log level: " + level);
}
spdlog::level::level_enum get_log_level(settings::enums::LogLevel level) {
    using Level = settings::enums::LogLevel;
    switch (level) {
        case Level::debug:
            return spdlog::level::debug;
        case Level::info:
            return spdlog::level::info;
        case Level::warn:
            return spdlog::level::warn;
        case Level::trace:
            return spdlog::level::trace;
        case Level::error:
            return spdlog::level::err;
        case Level::critical:
            return spdlog::level::critical;
        case Level::off:
            return spdlog::level::off;
        default:
            throw std::invalid_argument("Invalid log level: ");
    }
}

template <typename Mutex>
class ImGuiLogSink : public spdlog::sinks::base_sink<Mutex> {
    public:
        void draw(const char* title, bool& popen) {
            if (!popen) {
                return;
            }
            ImGui::Begin(title, &popen);

            std::lock_guard lock(mutex_);
            ImGui::BeginTable("Options", 2);
            ImGui::TableNextColumn();
            ImGui::Checkbox("Auto-scroll", &auto_scroll_);

            std::vector<const char*> names =
                common::enum_to_c_str_list<settings::enums::LogLevel>();

            static int item_current = static_cast<int>(settings::values.log_level.GetValue());
            ImGui::TableNextColumn();
            ImGui::Combo("log level", &item_current, names.data(), static_cast<int>(names.size()));
            ImGui::EndTable();
            const auto level =
                common::string_to_enum<settings::enums::LogLevel>(names[item_current]);
            settings::values.log_level.SetValue(level.value());
            ImGui::Separator();

            ImGui::BeginChild("LogRegion", ImVec2(0, 0), false,
                              ImGuiWindowFlags_HorizontalScrollbar);
            for (const auto& line : lines_) {
                ImVec4 color = ImVec4(1, 1, 1, 1);  // 默认白色

                if (line.find("[error]") != std::string::npos ||
                    line.find("ERROR") != std::string::npos) {
                    color = ImVec4(1.0F, 0.4F, 0.4F, 1.0F);  // 红色
                } else if (line.find("[warn]") != std::string::npos ||
                           line.find("WARNING") != std::string::npos ||
                           line.find("warning") != std::string::npos) {
                    if (item_current > static_cast<int>(settings::enums::LogLevel::warn)) {
                        continue;  // 过滤掉非当前级别的日志
                    }
                    color = ImVec4(1.0F, 1.0F, 0.4F, 1.0F);  // 黄色

                } else if (line.find("[info]") != std::string::npos ||
                           line.find("INFO") != std::string::npos) {
                    if (item_current > static_cast<int>(settings::enums::LogLevel::info)) {
                        continue;  // 过滤掉非当前级别的日志
                    }
                    color = ImVec4(0.6F, 1.0F, 0.6F, 1.0F);  // 绿色

                } else if (line.find("[debug]") != std::string::npos ||
                           line.find("DEBUG") != std::string::npos) {
                    color = ImVec4(0.6F, 0.8F, 1.0F, 1.0F);  // 蓝色
                    if (item_current > static_cast<int>(settings::enums::LogLevel::debug)) {
                        continue;  // 过滤掉非当前级别的日志
                    }
                }

                ImGui::PushStyleColor(ImGuiCol_Text, color);
                ImGui::TextUnformatted(line.c_str());
                ImGui::PopStyleColor();
            }
            if (auto_scroll_ && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
                ImGui::SetScrollHereY(1.0F);
            }
            ImGui::EndChild();
            ImGui::End();
        }

    protected:
        void sink_it_(const spdlog::details::log_msg& msg) override {
            std::lock_guard lock(mutex_);
            spdlog::memory_buf_t formatted;
            this->formatter_->format(msg, formatted);
            lines_.emplace_back(fmt::to_string(formatted));
            if (lines_.size() > 1000) {
                lines_.pop_front();  // 限制最大行数
            }
        }
        void flush_() override {}

    private:
        std::mutex mutex_;
        std::deque<std::string> lines_;
        bool auto_scroll_ = true;
};
using ImGuiLogSink_mt = ImGuiLogSink<std::mutex>;
class LoggerSystem {
    public:
        explicit LoggerSystem() : log_level_(get_log_level(settings::values.log_level.GetValue())) {
            constexpr auto* log_patten =
                "%^[%Y-%m-%d %H:%M:%S.%e] [%l] [thread %t] (%s:%# %!): %v%$";
            constexpr std::size_t queue_size = 1024;
            constexpr std::size_t thread_count = 2;
            spdlog::init_thread_pool(queue_size, thread_count);

            std::vector<spdlog::sink_ptr> sinks;
            if (settings::values.log_console.GetValue()) {
                const auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
                console_sink->set_level(log_level_);
                console_sink->set_pattern(log_patten);
                sinks.push_back(console_sink);
            }
            if (settings::values.log_file.GetValue()) {
                constexpr auto* file_patten = "[%Y-%m-%d %H:%M:%S.%e] [%l] : %v";
                const auto log_path = std::filesystem::path("logs/graphics.log");
                const auto file_sink =
                    std::make_shared<spdlog::sinks::basic_file_sink_mt>(log_path.string(), true);
                file_sink->set_level(log_level_);
                file_sink->set_pattern(file_patten);
                sinks.push_back(file_sink);
            }
            if (settings::values.use_debug_ui) {
                imgui_sink = std::make_shared<ImGuiLogSink_mt>();
                sinks.push_back(imgui_sink);
            }

            logger_ = std::make_shared<spdlog::async_logger>("multi_sink", sinks.begin(),
                                                             sinks.end(), spdlog::thread_pool(),
                                                             spdlog::async_overflow_policy::block);
            spdlog::set_default_logger(logger_);
            spdlog::set_pattern(log_patten);
            spdlog::set_level(log_level_);
            spdlog::flush_on(log_level_);
        }
        LoggerSystem(const LoggerSystem&) = default;
        LoggerSystem(LoggerSystem&&) noexcept = default;
        auto operator=(const LoggerSystem&) -> LoggerSystem& = default;
        auto operator=(LoggerSystem&&) noexcept -> LoggerSystem& = default;
        ~LoggerSystem() { spdlog::shutdown(); }

        void drawUi(bool& show) {
            if (show) {
                imgui_sink->draw("Console", show);
            }
            if (const auto level = get_log_level(settings::values.log_level.GetValue());
                log_level_ != level) {
                log_level_ = level;
                logger_->set_level(log_level_);
                spdlog::flush_on(log_level_);
            }
        }

        void update_level() {
            if (const auto level = get_log_level(settings::values.log_level.GetValue());
                log_level_ != level) {
                log_level_ = level;
                logger_->set_level(log_level_);
                spdlog::flush_on(log_level_);
            }
        }

    private:
        spdlog::level::level_enum log_level_ = spdlog::level::info;
        std::shared_ptr<ImGuiLogSink_mt> imgui_sink;
        std::shared_ptr<spdlog::async_logger> logger_;
};
std::unique_ptr<LoggerSystem> g_logger{nullptr};
}  // namespace

namespace common::logger {
void init() {
    if (!g_logger) {
        g_logger = std::make_unique<LoggerSystem>();
    }
}

void draw(bool& open) {
    if (g_logger) {
        g_logger->drawUi(open);
    }
}
void update_logger_level() {
    if (g_logger) {
        g_logger->update_level();
    }
}
void destroy() {
    g_logger.release();
}
}  // namespace common::logger