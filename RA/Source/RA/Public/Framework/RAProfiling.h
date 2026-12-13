#pragma once

#include "CoreMinimal.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "ProfilingDebugging/MiscTrace.h"

// 성능 측정용 표시. Unreal Insights(-trace=cpu,bookmark)와 CSV 프로파일러(csvprofile)에 같은 이름으로 남는다.
// Shipping에서는 트레이스·CSV가 꺼져 있어 아무 일도 하지 않는다.

// 함수 하나의 소요 시간 (Insights 타이밍 이벤트 + CSV 타이밍 열)
#define RA_PROFILE_SCOPE(Name) \
	TRACE_CPUPROFILER_EVENT_SCOPE(Name); \
	CSV_SCOPED_TIMING_STAT_GLOBAL(Name)

// 한 순간 표시 (Insights 북마크 + CSV 이벤트). Format은 문자열 리터럴이어야 한다.
#define RA_PROFILE_MARK(Format, ...) \
	TRACE_BOOKMARK(Format, ##__VA_ARGS__); \
	CSV_EVENT_GLOBAL(Format, ##__VA_ARGS__)
