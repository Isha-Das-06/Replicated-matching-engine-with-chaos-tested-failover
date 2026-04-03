#pragma once

#include "OrderBook.h"
#include "ObjectPool.h"
#include <vector>
#include <unordered_map>
#include <memory>
#include <optional>

namespace me {

class MatchingEngine {
public:
    MatchingEngine(size_t pool_capacity = 1000000);
    ~MatchingEngine() = default;

    // Submits a new order and returns a list of executions.
    // Duplicate (client_id, client_seq) submissions — e.g. a client retrying after
    // a failover, or Raft log replay — are dropped and return no executions.
    // client_seq must be strictly increasing per client.
    std::vector<Execution> submit_order(
        uint64_t client_id,
        uint64_t client_seq,
        Side side,
        OrderType type,
        uint64_t price,
        uint64_t quantity
    );

    // Cancels an existing order by ID
    bool cancel_order(uint64_t order_id);

    std::optional<uint64_t> get_best_bid() const { return order_book_.best_bid(); }
    std::optional<uint64_t> get_best_ask() const { return order_book_.best_ask(); }

private:
    OrderBook order_book_;
    ObjectPool<Order> order_pool_;
    
    // Quick lookup for cancels
    std::unordered_map<uint64_t, Order*> active_orders_;

    // Highest client_seq applied per client, for idempotent replay/retry
    std::unordered_map<uint64_t, uint64_t> last_applied_seq_;

    // Abstract monotonic sequence for tie-breaking
    uint64_t current_sequence_;
};

} // namespace me
