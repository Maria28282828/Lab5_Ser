#pragma once
#include "ILogger.h"
#include <memory>

class LoggingProxy : public ILogger {
private:
    std::shared_ptr<ILogger> currentLogger_;
    std::shared_ptr<ILogFormatter> formatter_;

public:
    LoggingProxy(std::shared_ptr<ILogger> initialLogger, std::shared_ptr<ILogFormatter> initialFormatter = nullptr)
        : currentLogger_(initialLogger), formatter_(initialFormatter) {
        if (currentLogger_ && formatter_) {
            currentLogger_->setFormatter(formatter_);
        }
    }

    void log(const LogEvent& event) override {
        if (currentLogger_) currentLogger_->log(event);
    }

    void setLogger(std::shared_ptr<ILogger> logger) {
        if (!logger) return;
        currentLogger_ = logger;
        if (formatter_) currentLogger_->setFormatter(formatter_);
    }

    void setFormatter(std::shared_ptr<ILogFormatter> formatter) override {
        if (!formatter) return;
        formatter_ = formatter;
        if (currentLogger_) currentLogger_->setFormatter(formatter_);
    }
};
