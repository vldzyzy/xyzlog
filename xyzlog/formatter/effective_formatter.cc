#include "effective_formatter.h"

#include <fmt/chrono.h>
#include <fmt/format.h>

#include "protobuf/effective_msg.pb.h"
#include "utils/sys_util.h"


namespace xyzlog {
void EffectiveFormatter::Format(const LogMsg& msg, MemoryBuf* dest) {
  EffectiveMsg msg_pb;
  msg_pb.set_level(static_cast<uint32_t>(msg.level));
  const auto now = std::chrono::system_clock::now();
  const auto timestamp_seconds =
      std::chrono::duration_cast<std::chrono::milliseconds>(
          now.time_since_epoch())
          .count();
  msg_pb.set_timestamp(static_cast<int64_t>(timestamp_seconds));
  msg_pb.set_pid(GetProcessId());
  msg_pb.set_tid(GetThreadId());
  msg_pb.set_line(static_cast<uint32_t>(msg.location.line));
  msg_pb.set_file_name(msg.location.file_name.data(),
                       msg.location.file_name.size());
  msg_pb.set_func_name(msg.location.func_name.data(),
                       msg.location.func_name.size());
  msg_pb.set_log_info(msg.message.data(), msg.message.size());

  std::string serialized;
  msg_pb.SerializeToString(dest);
  dest->append(serialized);
}
}  // namespace xyzlog
