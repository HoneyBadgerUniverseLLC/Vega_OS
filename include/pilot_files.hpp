// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "pilot_session.hpp"
namespace vega {
enum class PilotFileResult { ok, invalid_name, unavailable, exists, read_error, invalid_source, write_error, busy };
PilotFileResult pilot_save(const hb_pilot::Session&,const char* data_dir,const char* name);
PilotFileResult pilot_load(hb_pilot::Session&,const char* data_dir,const char* name);
const char* pilot_file_message(PilotFileResult);
}
