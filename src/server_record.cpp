#include <algorithm>
#include <numeric>

#include "server_record.h"
#include "utils.h"

ServerRecord::ServerRecord() {}

// * RFC 4689 : "...jitter should be measured independently of packet loss.""
// Average jitter is defined as the average value of the jitter of consecutive packet pairs.
float ServerRecord::calculate_jitter(std::vector<int>& rtts_us) {
    std::vector<int> clean_rtts_ms(received);
    for (size_t i = 0, j = 0; i < sent; i++) {
        if (rtts_us[i] == -1) continue;
        clean_rtts_ms[j++] = rtts_us[i] / 1000.f;
    }

    float res = 0;
    for (size_t i = 1; i < received; i++) {
        res += std::abs(clean_rtts_ms[i] - clean_rtts_ms[i - 1]);
    }
    res /= (received - 1);

    return res;
}

int ServerRecord::calculate(std::vector<int>& rtts_us) {
    sent = rtts_us.size();
    int lost = std::count(rtts_us.begin(), rtts_us.end(), -1);
    received = sent - lost;

    if (received == 0) {
        return -1;
    }

    min_rtt_ms = __INT_MAX__;
    for (size_t i = 0; i < sent; i++) {
        if (rtts_us[i] == -1) continue;
        float rtti_ms = rtts_us[i] / 1000.f;
        min_rtt_ms = std::min(min_rtt_ms, rtti_ms);
    }
    
    max_rtt_ms = *std::max_element(rtts_us.begin(), rtts_us.end()) / 1000.f;

    jitter_ms = calculate_jitter(rtts_us);

    total_rtt_ms = std::accumulate(rtts_us.begin(), rtts_us.end(), 0.0f) / 1000.f;
    avg_rtt_ms = total_rtt_ms / static_cast<float>(received);

    loss_percentage = 100.f * static_cast<float>(lost) / static_cast<float>(sent);

    return 0;
}