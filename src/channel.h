#pragma once
#include "storage.h"
#include <windows.h>

// One disposable frame at a time. A busy reader never stalls the worker.
class Channel {
    struct Block {
        volatile LONG busy, command, mode, capacity, preferBest, serial;
        int size;
        char bytes[8 * 1024 * 1024];
    };
    QSharedMemory memory;
    Block *block = nullptr;
    long serial = 0;

  public:
    Channel(QString id, bool create) : memory(id) {
        require(create ? memory.create(sizeof(Block)) : memory.attach(), "Cannot attach display buffer");
        block = static_cast<Block *>(memory.data());
        if (create)
            memset(block, 0, sizeof(Block));
    }
    void control(int cmd) { InterlockedExchange(&block->command, cmd); }
    int requested() const { return block->command; }
    void view(int m, int count, bool b) {
        InterlockedExchange(&block->mode, m);
        InterlockedExchange(&block->capacity, count);
        InterlockedExchange(&block->preferBest, b);
    }
    int capacity() const { return block->mode == 3 ? 0 : std::clamp(int(block->capacity), 10, 20); }
    bool best() const { return block->preferBest != 0; }
    void send(const Object &obj) {
        auto bytes = QCborValue::fromJsonValue(obj).toCbor();
        if (bytes.size() > sizeof(block->bytes) || InterlockedCompareExchange(&block->busy, 1, 0))
            return;
        block->size = int(bytes.size());
        memcpy(block->bytes, bytes.data(), bytes.size());
        InterlockedIncrement(&block->serial);
        InterlockedExchange(&block->busy, 0);
    }
    Object receive() {
        if (serial == block->serial || InterlockedCompareExchange(&block->busy, 1, 0))
            return {};
        QByteArray bytes(block->bytes, block->size);
        serial = block->serial;
        InterlockedExchange(&block->busy, 0);
        return QCborValue::fromCbor(bytes).toJsonValue().toObject();
    }
};
inline Object status(const Session &s, bool best) {
    auto top = s.best();
    Array chart;
    for (int i = std::max(0, int(s.history.size()) - 300); i < s.history.size(); i++)
        chart.append(s.history.at(i));
    auto net = s.model.network();
    if (best && top) {
        auto m = s.model;
        m.weights = top->weights;
        net = m.network();
    }
    return {{"gen", s.history.size()},
            {"flights", s.flights},
            {"steps", s.steps},
            {"chart", chart},
            {"network", net},
            {"winner", top ? top->report : Object{}},
            {"last", chart.isEmpty() ? Object{} : chart.last().toObject()}};
}
inline int worker(const QStringList &args) {
    Channel link(args.at(2), false);
    Session s = restore(readJson(args.at(3)));
    Trainer t{s, link.capacity()};
    auto parent = OpenProcess(SYNCHRONIZE, FALSE, args.at(4).toUInt());
    QElapsedTimer tick;
    tick.start();
    Object frame = status(s, link.best());
    auto send = [&]() {
        t.capacity = link.capacity();
        if (!t.capacity)
            t.recent = Array{};
        frame["recent"] = t.recent;
        link.send(frame);
        tick.restart();
    };
    t.publish = [&]() {
        if (tick.elapsed() > 50)
            send();
    };
    t.stop = [&]() {
        return link.requested() == 2 || (parent && WaitForSingleObject(parent, 0) == WAIT_OBJECT_0);
    };
    for (int i = 0; i < s.c.generations; i++) {
        if (!t.generation())
            break;
        frame = status(s, link.best());
        send();
        if (link.requested() || t.stop())
            break;
    }
    if (parent)
        CloseHandle(parent);
    saveSession(s, args.at(3));
    return 0;
}
