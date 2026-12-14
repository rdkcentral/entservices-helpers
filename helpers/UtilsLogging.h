/**
* If not stated otherwise in this file or this component's LICENSE
* file the following copyright and licenses apply:
*
* Copyright 2024 RDK Management
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
* http://www.apache.org/licenses/LICENSE-2.0
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
**/

#pragma once

#include <syscall.h>
#include <core/Serialization.h>
#include <messaging/Control.h>
#include <messaging/MessageUnit.h>
#include <messaging/TextMessage.h>
#include <messaging/TraceCategories.h>
#include <messaging/TraceControl.h>
namespace Utils
{
namespace Logging
{
class Trace {
public:
    Trace() = delete;
    Trace(const Trace& a_Copy) = delete;
    Trace& operator=(const Trace& a_RHS) = delete;
    ~Trace() = default;

    explicit Trace(const string& text)
        : _text(WPEFramework::Core::ToString(text))
    {
    }
    Trace(const TCHAR formatter[], ...)
    {
        va_list ap;
        va_start(ap, formatter);
        WPEFramework::Trace::Format(_text, formatter, ap);
        va_end(ap);
    }
    inline const char* Data() const
    {
        return (_text.c_str());
    }
    inline uint16_t Length() const
    {
        return (static_cast<uint16_t>(_text.length()));
    }

private:
    std::string _text;
};
class Debug {
public:
    Debug() = delete;
    Debug(const Debug& a_Copy) = delete;
    Debug& operator=(const Debug& a_RHS) = delete;
    ~Debug() = default;

    explicit Debug(const string& text)
        : _text(WPEFramework::Core::ToString(text))
    {
    }
    Debug(const TCHAR formatter[], ...)
    {
        va_list ap;
        va_start(ap, formatter);
        WPEFramework::Trace::Format(_text, formatter, ap);
        va_end(ap);
    }
    inline const char* Data() const
    {
        return (_text.c_str());
    }
    inline uint16_t Length() const
    {
        return (static_cast<uint16_t>(_text.length()));
    }

private:
    std::string _text;
};
}
}

#define LOGTRACE(fmt, ...) TRACE_GLOBAL(Utils::Logging::Trace, (_T("[%d] " fmt), (int)syscall(SYS_gettid), ##__VA_ARGS__))
#define LOGDBG(fmt, ...) TRACE_GLOBAL(Utils::Logging::Debug, (_T("[%d] " fmt), (int)syscall(SYS_gettid), ##__VA_ARGS__))
#define LOGINFO(fmt, ...) TRACE_GLOBAL(WPEFramework::Trace::Information, (_T("[%d] " fmt), (int)syscall(SYS_gettid), ##__VA_ARGS__))
#define LOGWARN(fmt, ...) TRACE_GLOBAL(WPEFramework::Trace::Warning, (_T("[%d] " fmt), (int)syscall(SYS_gettid), ##__VA_ARGS__))
#define LOGERR(fmt, ...) TRACE_GLOBAL(WPEFramework::Trace::Error, (_T("[%d] " fmt), (int)syscall(SYS_gettid), ##__VA_ARGS__))

#define LOG_DEVICE_EXCEPTION0() LOGWARN("Exception caught: code=%d message=%s", err.getCode(), err.what());
#define LOG_DEVICE_EXCEPTION1(param1) LOGWARN("Exception caught" #param1 "=%s code=%d message=%s", param1.c_str(), err.getCode(), err.what());
#define LOG_DEVICE_EXCEPTION2(param1, param2) LOGWARN("Exception caught " #param1 "=%s " #param2 "=%s code=%d message=%s", param1.c_str(), param2.c_str(), err.getCode(), err.what());
