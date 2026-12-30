#pragma once
#include "trainer.h"

inline QString encode(const Data &data) {
    return QString::fromLatin1(QByteArrayView(reinterpret_cast<const char *>(data.data()), data.size() * 4)
                                   .toByteArray()
                                   .toBase64());
}
inline Data decode(QJsonValue value, qsizetype size) {
    QByteArray raw =
        QByteArray::fromBase64(value.toString().toLatin1(), QByteArray::AbortOnBase64DecodingErrors);
    require(raw.size() == 4 * size, "Invalid tensor length");
    Data v(size);
    memcpy(v.data(), raw.constData(), raw.size());
    for (float x : v)
        require(std::isfinite(x) && abs(x) < 1e25, "Invalid tensor data");
    return v;
}
inline Object pack(const Statistics &stats) {
    Array rows;
    for (int i = 0; i < 13; i++)
        rows.append(Array{stats.sum[i], stats.squares[i]});
    return {{"count", stats.count}, {"data", rows}};
}
inline Statistics unpack(QJsonValue v) {
    Statistics out;
    out.count = v["count"].toInteger(-1);
    auto rows = v["data"].toArray();
    require(out.count >= 0 && rows.size() == 13, "Invalid normalization");
    for (int i = 0; i < 13; i++) {
        auto row = rows.at(i).toArray();
        require(row.size() == 2 && row.at(0).isDouble() && row.at(1).isDouble() && row.at(1).toDouble() >= 0,
                "Invalid observation statistics");
        out.sum[i] = row.at(0).toDouble();
        out.squares[i] = row.at(1).toDouble();
    }
    return out;
}
inline Object snapshot(const Session &s) {
    Object winners;
    for (auto it = s.winners.constBegin(); it != s.winners.constEnd(); ++it)
        winners[it.key()] =
            Object{{"report", it->report}, {"weights", encode(it->weights)}, {"stats", pack(it->stats)}};
    auto &m = s.model;
    return {{"format", "Orbit/1"},
            {"settings", s.c.json()},
            {"weights", encode(m.weights)},
            {"m", encode(m.momentum)},
            {"v", encode(m.variance)},
            {"updates", m.updates},
            {"stats", pack(s.stats)},
            {"winners", winners},
            {"history", s.history},
            {"flights", s.flights},
            {"steps", s.steps},
            {"last", s.history.isEmpty() ? QJsonValue() : s.history.last()},
            {"generations", s.history.size()},
            {"savedAt", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
            {"resume", true}};
}
inline Session restore(Object doc) {
    require(doc["format"].toString() == "Orbit/1" && doc["resume"].toBool(),
            "Unsupported session. Choose an Orbit session.");
    auto config = doc["settings"].toObject();
    Settings c(config);
    require(config == c.json(), "Incomplete settings");
    Session s(c);
    auto &m = s.model;
    auto count = m.weights.size();
    m.weights = decode(doc["weights"], count);
    m.momentum = decode(doc["m"], count);
    m.variance = decode(doc["v"], count);
    for (float x : m.variance)
        require(x >= 0, "Invalid optimizer variance");
    m.updates = doc["updates"].toInt(-1);
    s.stats = unpack(doc["stats"]);
    s.history = doc["history"].toArray();
    require(doc["history"].isArray() && doc["winners"].isObject() &&
                s.history.size() == doc["generations"].toInt(-1) && m.updates >= 0,
            "Incomplete session");
    int index = 0;
    for (QJsonValue r : s.history) {
        require(r["generation"].toInt() == ++index && r["games"].toInt() > 0 && r["steps"].toInteger() > 0 &&
                    r["rate"].toDouble(-1) >= 0 && r["rate"].toDouble() <= 1,
                "Invalid training history");
        s.flights += r["games"].toInt();
        s.steps += r["steps"].toInteger();
    }
    require(s.steps == s.stats.count && s.flights == doc["flights"].toInteger(-1) &&
                s.steps == doc["steps"].toInteger(-1),
            "Session totals disagree");
    auto winners = doc["winners"].toObject();
    for (auto it = winners.constBegin(); it != winners.constEnd(); ++it) {
        QJsonValue w = it.value();
        auto report = w["report"].toObject();
        int gen = report["generation"].toInt();
        require(gen > 0 && gen <= s.history.size() && s.history.at(gen - 1).toObject() == report &&
                    !report["partial"].toBool(),
                "Invalid best generation");
        auto task = QJsonDocument::fromJson(it.key().toUtf8()).object();
        require(!task.isEmpty(), "Invalid task group");
        auto key = Settings::taskKey(task);
        Winner candidate{unpack(w["stats"]), decode(w["weights"], count), report};
        // Older sessions may have separate winners for equivalent gravity lists.
        auto old = s.winners.constFind(key);
        if (old == s.winners.cend() || old->beats(report["rate"].toDouble(), report["mean"].toDouble()))
            s.winners[key] = std::move(candidate);
    }
    return s;
}
inline Object readJson(QString path) {
    QFile f(path);
    require(f.open(QFile::ReadOnly), "Cannot open " + path);
    require(f.size() < 128 * 1024 * 1024, "File too large");
    auto doc = QJsonDocument::fromJson(f.readAll());
    require(doc.isObject(), "Invalid JSON file");
    return doc.object();
}
inline void saveSession(const Session &s, QString path) {
    auto bytes = QJsonDocument(snapshot(s)).toJson(QJsonDocument::Compact);
    require(bytes.size() < 128 * 1024 * 1024, "Session exceeds file limit");
    restore(QJsonDocument::fromJson(bytes).object());
    QSaveFile f(path);
    require(f.open(QFile::WriteOnly) && f.write(bytes) == bytes.size() && f.commit(),
            "Unable to save " + path);
}
