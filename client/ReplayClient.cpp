#include "ReplayClient.h"
#include <chrono>
#include <iostream>
#include <algorithm>

namespace client {

ReplayClient::ReplayClient(me::MatchingEngine& engine) : engine_(engine) {}

void ReplayClient::replay(const std::vector<LobsterMessage>& messages) {
    if (messages.empty()) {
        std::cout << "No messages to replay.\n";
        return;
    }

    std::vector<long long> latencies;
    latencies.reserve(messages.size());
    
    uint64_t client_seq = 0;

    auto start_time = std::chrono::high_resolution_clock::now();

    for (const auto& msg : messages) {
        // Event type 1 is Submission (Limit Order)
        if (msg.event_type == 1) {
            me::Side side = (msg.direction == 1) ? me::Side::BUY : me::Side::SELL;
            auto t1 = std::chrono::high_resolution_clock::now();
            engine_.submit_order(1, ++client_seq, side, me::OrderType::LIMIT, msg.price, msg.size);
            auto t2 = std::chrono::high_resolution_clock::now();
            // Only submitted orders count toward the latency distribution —
            // timing skipped messages would drag the p99 down artificially.
            latencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count());
        }
        // Event 2/3 (cancels) are skipped in the Phase 1 standalone benchmark:
        // LOBSTER order IDs are not yet mapped to our internal engine IDs.
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto total_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();

    if (latencies.empty()) {
        std::cout << "No submission messages replayed; nothing to report.\n";
        return;
    }

    std::sort(latencies.begin(), latencies.end());
    size_t p99_idx = std::min(latencies.size() - 1, static_cast<size_t>(latencies.size() * 0.99));
    long long p99_latency = latencies[p99_idx];

    double total_sec = total_ns / 1e9;
    double throughput = (total_sec > 0) ? latencies.size() / total_sec : 0.0;

    std::cout << "--- Benchmark Results ---\n";
    std::cout << "Total Orders: " << latencies.size() << "\n";
    std::cout << "Throughput:   " << throughput << " orders/sec\n";
    std::cout << "p99 Latency:  " << p99_latency << " ns\n";
    std::cout << "-------------------------\n";
}

} // namespace client
