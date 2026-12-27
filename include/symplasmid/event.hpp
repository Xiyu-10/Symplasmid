#pragma once

#include <atomic>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <type_traits>
#include <unordered_map>
namespace symplasmid {
class EventEmitter {
public:
  template <typename Event, typename Fn> int on(Fn &&fn) {
    static_assert(std::is_invocable_v<std::decay_t<Fn> &, Event &>,
                  "Callback must be invocable with (Event&)");
    return addListener<Event>(
        std::function<void(Event &)>(std::forward<Fn>(fn)), false);
  }
  template <typename Event, typename Fn> int once(Fn &&fn) {
    static_assert(std::is_invocable_v<std::decay_t<Fn> &, Event &>,
                  "Callback must be invocable with (Event&)");
    return addListener<Event>(
        std::function<void(Event &)>(std::forward<Fn>(fn)), true);
  }

  template <typename Event> bool off(int id) {
    return removeEntry(typeId<Event>(), id);
  }

  template <typename Event> void offAll() { removeAll(typeId<Event>()); }

  void offAll() { removeAll(); }

  template <typename Event> void emit(Event &event) {
    dispatch(typeId<Event>(), [&event](const std::shared_ptr<EntryBase> &base) {
      auto e = std::static_pointer_cast<Entry<Event>>(base);
      e->fn(event);
    });
  }

  template <typename Event> std::size_t listenerCount() const {
    return count(typeId<Event>());
  }

  bool empty() const {
    std::lock_guard<std::mutex> lock(*mutex_);
    return listeners_.empty();
  }

  template <typename Event> bool empty() {
    std::lock_guard<std::mutex> lock(*mutex_);
    return listeners_.empty() || listeners_[typeId<Event>()].empty();
  }

private:
  struct EntryBase {
    int id;
    bool once;
    std::atomic<bool> active{true};
    EntryBase(int i, bool o) : id(i), once(o) {}
    virtual ~EntryBase() = default;
  };

  template <typename Event> struct Entry final : EntryBase {
    std::function<void(Event &)> fn;
    Entry(int i, bool o, std::function<void(Event &)> f)
        : EntryBase(i, o), fn(std::move(f)) {}
  };

  using ListenerList = std::vector<std::shared_ptr<EntryBase>>;

  signed long nextId_ = std::numeric_limits<long>().min();
  mutable std::unique_ptr<std::mutex> mutex_ = std::make_unique<std::mutex>();
  std::unordered_map<const void *, ListenerList> listeners_;

  template <typename Event> static const void *typeId() {
    static char id = 0;
    return &id;
  }

  template <typename Event>
  int addListener(std::function<void(Event &)> fn, bool once) {
    std::lock_guard<std::mutex> lock(*mutex_);
    int id = nextId_++;
    listeners_[typeId<Event>()].push_back(
        std::make_shared<Entry<Event>>(id, once, std::move(fn)));
    return id;
  }

  bool removeEntry(const void *key, int id) {
    std::lock_guard<std::mutex> lock(*mutex_);
    auto it = listeners_.find(key);
    if (it == listeners_.end())
      return false;
    auto &list = it->second;
    auto pos = std::find_if(
        list.begin(), list.end(),
        [id](const std::shared_ptr<EntryBase> &e) { return e->id == id; });
    if (pos == list.end())
      return false;
    (*pos)->active.store(false, std::memory_order_release);
    list.erase(pos);
    if (list.empty())
      listeners_.erase(it);
    return true;
  }

  void removeAll(const void *key) {
    std::lock_guard<std::mutex> lock(*mutex_);
    auto it = listeners_.find(key);
    if (it == listeners_.end())
      return;
    for (auto &e : it->second)
      e->active.store(false, std::memory_order_release);
    listeners_.erase(it);
  }

  void removeAll() {
    std::lock_guard<std::mutex> lock(*mutex_);
    for (auto &kv : listeners_)
      for (auto &e : kv.second)
        e->active.store(false, std::memory_order_release);
    listeners_.clear();
  }

  std::size_t count(const void *key) const {
    std::lock_guard<std::mutex> lock(*mutex_);
    auto it = listeners_.find(key);
    return it == listeners_.end() ? 0 : it->second.size();
  }

  template <typename Callback> void dispatch(const void *key, Callback &&cb) {
    ListenerList snapshot;
    {
      std::lock_guard<std::mutex> lock(*mutex_);
      auto it = listeners_.find(key);
      if (it == listeners_.end())
        return;
      snapshot = it->second;
    }
    for (auto &base : snapshot) {
      if (base->once) {
        bool expected = true;
        if (!base->active.compare_exchange_strong(expected, false,
                                                  std::memory_order_acq_rel)) {
          continue;
        }
        removeEntry(key, base->id);
      } else {
        if (!base->active.load(std::memory_order_acquire))
          continue;
      }
      cb(base);
    }
  }
};

template <typename T> class Event {
private:
  EventEmitter &source_;

public:
  using Handler = std::function<void(T &)>;
  Event(EventEmitter &src) : source_(src) {};
  int subscribe(Handler &h) { source_.on<T>(h); }
  int unsubscribe(Handler &h) { source_.off<T>(h); }
};

struct ReadyEvent {};
} // namespace symplasmid

#define SYMPLASMID_EMIT(event, ...)                                            \
  {                                                                            \
    event ev{__VA_ARGS__};                                                     \
    emit<event>(ev);                                                           \
  }