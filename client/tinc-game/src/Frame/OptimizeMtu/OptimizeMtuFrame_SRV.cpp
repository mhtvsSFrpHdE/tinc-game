#include <chrono>
#include <boost/process.hpp>
#include <boost/process/windows.hpp>
#include "OptimizeMtuFrame.h"
#include <sstream>
#include <thread>
#include "resource/String_SRV.h"
#include "resource/Resource_SRV_Bat.h"

struct MeasureMtuResult {
    enum class Enum {
        NoResult,
        Pass,
        DF
    };
};

MeasureMtuResult::Enum MeasureMTU(std::wstring ipAddress, int mtu, OptimizeMtuFrame* frame) {
    const int PING_OVERHEAD = 28;
    auto pingMtu = mtu - PING_OVERHEAD;
    auto result = MeasureMtuResult::Enum::NoResult;

    namespace bp = boost::process;
    namespace sr = String_SRV;
    namespace rsb = Resource_SRV::Bat;

    bp::ipstream is;
    bp::child c(bp::shell(), bp::args({ rsb::cmdRumCommand, rsb::ping437, ipAddress, std::to_wstring(pingMtu) }), bp::std_out > is, bp::windows::hide);

    std::string line;
    while (std::getline(is, line)) {
        // "Reply from <ip address>: bytes=..."
        if (line.find(std::string(": b")) != std::string::npos) {
            auto wline = String_SRV::ForceToStdWstring(line);
            frame->CallAfter(&OptimizeMtuFrame::API_UI_ReportStatus, wline);
            result = MeasureMtuResult::Enum::Pass;
            continue;
        }
        // "Request timed out." || "Reply from <ip address>: Destination host unreachable."
        if (line.length() == 19 || line.find(std::string(": D")) != std::string::npos) {
            auto wline = String_SRV::ForceToStdWstring(line);
            frame->CallAfter(&OptimizeMtuFrame::API_UI_ReportStatus, wline);
            continue;
        }
        // "Packet needs to be fragmented but DF set."
        if (line.length() == 42 && line[34] == 'D' && line[35] == 'F') {
            auto wline = String_SRV::ForceToStdWstring(line);
            frame->CallAfter(&OptimizeMtuFrame::API_UI_ReportStatus, wline);
            result = MeasureMtuResult::Enum::DF;
            continue;
        }
    }

    c.wait();
    return result;
}

/// <summary>
/// Effective range is 576 ~ 1500, other range may work but undefined behavior
/// </summary>
/// <param name="min"></param>
/// <param name="max"></param>
/// <returns></returns>
int MtuHalfSearch(std::wstring ipAddress, OptimizeMtuFrame* frame, int min = 576, int max = 1500) {
    // This algorithm can't properly handle mid == max
    // Set a delicated upper boundary to let max fall into range between min and upper boundary
    int upperBoundary = max + 1;

    int failedCount = 0;
    int recentSuccessValue = 0;
    bool stopNextLoop = false;
    while (stopNextLoop == false) {
        int diff = upperBoundary - min;

        bool divisible = diff > 1;
        if (divisible == false) {
            // break now or perform do-while this time?
            if (min == recentSuccessValue) {
#if VERBOSE == 1
                if (verbose) {
                    std::cout << "Min: " << min << " UpperBoundary: " << upperBoundary << " Diff: " << diff << " Min == RecentSuccessValue" << std::endl;
        }
#endif
                break;
    }
            stopNextLoop = true;
}

        int halfDiff = diff / 2;

#if VERBOSE == 1
        if (verbose) {
            std::cout << "Min: " << min << " UpperBoundary: " << upperBoundary << " Diff: " << diff;
        }
#endif

        int mid = min + halfDiff;
#if VERBOSE == 1
        if (verbose) {
            std::cout << " Mid: " << mid;
        }
#endif
        auto testMidResult = MeasureMTU(ipAddress, mid, frame);

        if (testMidResult == MeasureMtuResult::Enum::Pass) {
            recentSuccessValue = mid;
            frame->API_UI_ReportMTU_IPv4(recentSuccessValue);
#if VERBOSE == 1
            if (verbose) {
                std::cout << " TestMid: true" << std::endl;
        }
#endif
            min = min + halfDiff;
        }
        else if (testMidResult == MeasureMtuResult::Enum::DF) {
#if VERBOSE == 1
            if (verbose) {
                std::cout << " TestMid: false" << std::endl;
            }
#endif
            upperBoundary = upperBoundary - halfDiff;
        }
        else if (testMidResult == MeasureMtuResult::Enum::NoResult) {
            failedCount++;
            if (failedCount > 2) {
                return 0;
            }
        }

        const auto PING_DELAY_PREVENT_ABUSE = std::chrono::milliseconds(500);
        std::this_thread::sleep_for(PING_DELAY_PREVENT_ABUSE);
    }
#if VERBOSE == 1
    if (verbose) {
        std::cout << "Result: " << recentSuccessValue << std::endl;
    }
#endif

    return recentSuccessValue;
}

void OptimizeMtuFrame::API_SRV_StartMeasureMTU(std::wstring ipAddress)
{
    auto mtuResult = MtuHalfSearch(ipAddress, this);

    if (mtuResult != 0) {
        const int IPV6_OVERHEAD = 20;
        CallAfter(&OptimizeMtuFrame::API_UI_ReportMTU_IPv6, mtuResult - IPV6_OVERHEAD);
        CallAfter(&OptimizeMtuFrame::API_UI_EndMeasureMTU, true, L"");
    }
    else {
        CallAfter(&OptimizeMtuFrame::API_UI_EndMeasureMTU, false, L"Check your connection or use another IP address\r");
    }
}
