#include "console_sink.h"

#include "formatter/default_formatter.h"


namespace xyzlog {

ConsoleSink::ConsoleSink() : formatter_(std::make_unique<DefaultFormatter>()) {}

void ConsoleSink::Log(const LogMsg& msg) {
  MemoryBuf buf;
  formatter_->Format(msg, &buf);
  fmt::println(buf);
}

void ConsoleSink::SetFormatter(std::unique_ptr<Formatter> formatter) {
  formatter_ = std::move(formatter);
}

}  // namespace xyzlog