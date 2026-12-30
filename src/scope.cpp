#include "scope.h"

void Scope::landscape(double W, double H) {
    sky = QImage(qCeil(W), qCeil(H), QImage::Format_ARGB32_Premultiplied);
    QPainter p(&sky);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient dusk(0, 0, 0, H);
    dusk.setColorAt(0, C("#060e22"));
    dusk.setColorAt(.52, C("#1d3056"));
    dusk.setColorAt(.78, C("#63466b"));
    dusk.setColorAt(.93, C("#f79570"));
    dusk.setColorAt(1, C("#352338"));
    p.fillRect(sky.rect(), dusk);
    Random rng(824);
    for (int i = 0; i < W * H / 650; i++) {
        int x = rng() % int(W), y = rng() % int(.82 * H);
        p.setPen(
            QPen(C(210, 240, 255, 40 + rng() % 190), .5 + (rng() % 18) * .075, Qt::SolidLine, Qt::RoundCap));
        p.drawPoint(x, y);
        if (i % 47 == 0) {
            p.setPen(C(200, 225, 255, 80));
            p.drawLine(x - 3, y, x + 3, y);
            p.drawLine(x, y - 4, x, y + 4);
        }
    }
    // A banded planet, atmospheric rim and tilted dust ring.
    p.save();
    p.translate(W * .78, H * .29);
    p.rotate(-17);
    double r = std::min(W * .112, H * .148);
    QRadialGradient haze(0, 0, 2 * r);
    haze.setColorAt(.4, C(132, 163, 255, 92));
    haze.setColorAt(1, Qt::transparent);
    p.setPen(Qt::NoPen);
    p.setBrush(haze);
    p.drawEllipse(P(), 2 * r, 2 * r);
    p.setBrush(Qt::NoBrush);
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 135; i <= 203; i += 2) {
            double rx = r * i / 100, ry = rx * .165;
            p.setPen(QPen(C(203, 182, 228, i > 176 ? 45 : 16), 1));
            p.drawArc(QRectF(-rx, -ry, 2 * rx, 2 * ry), pass * 180 * 16, 180 * 16);
        }
        if (pass)
            break;
        QPainterPath disk;
        disk.addEllipse(P(), r, r);
        p.save();
        p.setClipPath(disk);
        QRadialGradient body(-r * .48, -r * .64, 1.7 * r);
        body.setColorAt(0, C("#afa4d8"));
        body.setColorAt(.38, C("#7667ab"));
        body.setColorAt(.78, C("#303563"));
        body.setColorAt(1, C("#151f42"));
        p.fillPath(disk, body);
        for (double i = -r; i < r; i += 1.8) {
            p.setPen(QPen(C(255, 200, 182, 5 + rng() % 32), 1 + rng() % 4));
            p.drawArc(QRectF(-1.6 * r, i - r * .5, 3.2 * r, r * .55), 180 * 16, 180 * 16);
        }
        p.restore();
        p.setPen(QPen(C(220, 220, 255, 200), 1.5));
        p.drawArc(QRectF(-r, -r, 2 * r, 2 * r), 40 * 16, 110 * 16);
    }
    p.restore();
    for (int i = 0; i < 4; i++) {
        C base = QList<C>{"#593f65", "#362d54", "#24243e", "#111829"}[i];
        QPolygonF mountains{{0, H}};
        double y = 0;
        for (int j = 0; j <= 90; j++) {
            double x = W * j / 90.;
            y = .76 + .055 * i - .10 * abs(j - 45) / 45. + .04 * sin(.22 * j + 1.73 * i) +
                .035 * sin(.44 * j + .8 * i) + .022 * (rng() % 101) / 100;
            y = std::min(.96, y + .09 * exp(-pow((j - 45) / 13., 2)));
            mountains << P(x, y * H);
        }
        mountains << P(W, H);
        p.setPen(Qt::NoPen);
        p.setBrush(base);
        p.drawPolygon(mountains);
        for (int j = 1; j < 90; j++) {
            p.setBrush(C(255, 191, 171, 8 + rng() % 26));
            if (mountains[j + 1].y() > mountains[j].y())
                p.drawPolygon(QPolygonF{mountains[j], mountains[j + 1], mountains[j] + P(19, H * .10)});
        }
    }
    p.fillRect(QRectF(0, .93 * H, W, .08 * H), C("#101729"));
    for (int i = 0; i < 200; i++) {
        p.setPen(C(111, 108, 141, 70));
        int x = rng() % int(W), y = H * (.94 + .06 * (rng() % 100) / 100.);
        p.drawLine(x, y, x + int(rng() % 10), y);
    }
}

// A small lit mesh, projected orthographically. The vehicle still flies in the XY plane.
static void drawHull(QPainter &p, double bank, QVector3D light) {
    constexpr int count = 16;
    constexpr float radius[] = {0, 5, 7.7f, 7.7f, 7.7f, 7.7f, 5};
    constexpr float y[] = {-25, -15, -8, 7, 12, 15, 18};

    auto vertex = [&](int ring, int k) {
        double t = bank + 2 * pi * k / count;
        return QVector3D(float(radius[ring] * sin(t)), y[ring], float(radius[ring] * cos(t)));
    };
    for (int band = 0; band < 6; ++band) {
        for (int k = 0; k < count; k++) {
            auto a = vertex(band, k), b = vertex(band, k + 1), c = vertex(band + 1, k + 1),
                 d = vertex(band + 1, k);
            auto normal = QVector3D::normal(c - d, d - a);
            if (normal.z() <= 0)
                continue;
            auto base = QColor(band == 0 || band == 3 ? "#ff6437" : band == 5 ? "#607a99" : "#e7f3ff");
            auto brightness = .42 + .65 * std::max(0.f, QVector3D::dotProduct(normal, light));
            base = base.darker(int(100 / brightness));
            p.setBrush(base);
            p.setPen(QPen(base, .65));
            p.drawPolygon(QPolygonF{a.toPointF(), b.toPointF(), c.toPointF(), d.toPointF()});
        }
    }
}

void Scope::scene(QPainter &p, double W, double H) {
    if (sky.width() != qCeil(W) || sky.height() != qCeil(H))
        landscape(W, H);
    p.drawImage(P(), sky);
    // A companion sun traverses the sky. Keep its clock separate from flight time.
    P sun(.22 * W, .24 * H);
    if (desk->skyMotion) {
        double phase = desk->skyTime * .115;
        sun = P(W * (.43 + .31 * sin(phase - 1.2)), H * (.35 - .105 * cos(phase - 1.2)));
        double r = std::min(W, H) * .023;
        QRadialGradient halo(sun, 8 * r);
        halo.setColorAt(0, C(255, 248, 210));
        halo.setColorAt(.13, C(255, 184, 114, 128));
        halo.setColorAt(.46, C(255, 149, 104, 38));
        halo.setColorAt(1, C(255, 125, 90, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(halo);
        p.drawEllipse(sun, 8 * r, 8 * r);
        p.setBrush(C("#fff4cc"));
        p.drawEllipse(sun, r, r);
        for (int i = 0; i < 3; ++i) {
            double u = fmod(desk->skyTime + i * 7.3, 23.) / 1.55;
            if (u > 1)
                continue;
            P head(W * (.08 + i * .23 + .27 * u), H * (.16 + .24 * u));
            P tail = head - P(.09 * W, .08 * H);
            QLinearGradient trail(tail, head);
            trail.setColorAt(0, C(158, 209, 255, 0));
            trail.setColorAt(1, C(222, 239, 255, int(200 * sin(pi * u))));
            p.setPen(QPen(trail, 1.35));
            p.drawLine(tail, head);
        }
    }
    const auto &c = desk->session.c;
    double ground = .93 * H, s = std::min(.82 * H / c.height, .93 * W / (1.30 * c.width));
    double pad = c.pad * s * .5;
    p.setPen(QPen(C(192, 248, 255, 65), 1, Qt::DashLine));
    p.drawLine(P(W / 2, ground - 10), P(W / 2, H * .15));
    for (int i = 1; i < 6; i++) {
        double y = ground - i * c.height * s / 6;
        p.setPen(C(181, 208, 239, 115));
        p.drawLine(P(W - 16, y), P(W - 7, y));
        label(p, W - 49, y + 4, QString::number(int(i * c.height / 6)) + "m", muted, 10);
    }
    p.fillRect(QRectF(W / 2 - pad, ground, 2 * pad, 6), C("#34495d"));
    p.fillRect(QRectF(W / 2 - pad, ground - 2, 2 * pad, 3), mint);
    for (int side : {-1, 1}) {
        double x = W / 2 + side * pad;
        p.setPen(QPen(C("#8ebac2"), 2));
        p.drawLine(P(x, ground), P(x, ground - 11));
        p.setPen(Qt::NoPen);
        p.setBrush(mint);
        p.drawEllipse(P(x, ground - 11), 2., 2.);
        p.setBrush(C(84, 228, 202, 45));
        p.drawEllipse(P(x, ground - 11), 8., 8.);
    }
    label(p, W / 2 - 20, std::min(H - 2., ground + 19), "PAD 01", mint, H < 300 ? 9 : 11);
    auto map = [&](Array f) { return P(W / 2 + f.at(0).toDouble() * s, ground - f.at(1).toDouble() * s); };
    auto rocket = [&](Array frame, bool ghost, int event) {
        auto pos = map(frame);
        double power = frame.at(3).toDouble();
        double length = std::max(12., s * c.length);
        p.save();
        p.translate(pos);
        p.rotate(frame.at(2).toDouble() * 180 / pi);
        p.scale(length / 48 * std::clamp((c.beam / c.length) / .35, .5, 2.), length / 48);
        p.setPen(Qt::NoPen);
        if (power > .01 && !event) {
            p.save();
            p.translate(0, 19);
            p.rotate(frame.at(4).toDouble() * 12);
            double plume = 10 + power * (47 + 3 * sin(frame.at(5).toDouble() * 2.7));
            QLinearGradient jet(0, 0, 0, plume);
            jet.setColorAt(0, Qt::white);
            jet.setColorAt(.35, C("#ffc459"));
            jet.setColorAt(1, C(255, 71, 29, 0));
            p.setBrush(jet);
            p.drawPolygon(QPolygonF{{-5, 0}, {5, 0}, {7, 12}, {0, plume}, {-7, 10}});
            p.restore();
        }
        p.setBrush(C("#303958"));
        p.drawRect(QRectF(-6, 12, 12, 9));
        for (int k : {-1, 1}) {
            p.save();
            p.scale(k, 1);
            p.setPen(QPen(C("#d6e4f3"), 1.5));
            p.drawLine(6, 11, 13, 23);
            p.drawLine(10, 23, 16, 23);
            p.setPen(Qt::NoPen);
            p.setBrush(C("#ff6844"));
            p.drawPolygon(QPolygonF{{4, 0}, {12, 12}, {12, 18}, {4, 14}});
            p.restore();
        }
        auto delta = (sun - pos) / H;
        auto local = QTransform().rotateRadians(-frame[2].toDouble()).map(delta);
        auto light = (desk->skyMotion ? QVector3D(local.x(), local.y(), .36f) : QVector3D(-.65f, -.25f, .68f))
                         .normalized();
        if (desk->mesh)
            drawHull(p, .22 * sin(frame[2].toDouble() * 3), light);
        else {
            QLinearGradient shell(-8, 0, 8, 0);
            shell.setColorAt(0, C("#93aece"));
            shell.setColorAt(desk->skyMotion ? .5 + .35 * light.x() : .35, Qt::white);
            shell.setColorAt(1, C("#8497bb"));
            QPainterPath hull;
            hull.moveTo(0, -24);
            hull.quadTo(-10, -17, -7, 15);
            hull.lineTo(7, 15);
            hull.quadTo(10, -17, 0, -24);
            p.fillPath(hull, shell);
            p.setBrush(C("#ff6944"));
            p.drawPolygon(QPolygonF{{0, -25}, {-5, -15}, {5, -15}});
            p.drawRect(QRectF(-7, 8, 14, 4));
        }
        p.setPen(QPen(C("#233650"), 2));
        p.setBrush(C("#42d7f1"));
        p.drawEllipse(P(0, -5), 4., 4.);
        p.restore();
        if (event) {
            C col = event == 1 ? mint : orange;
            label(p, pos.x() + 6, pos.y() - 9, QStringList{"", "OK", "X", ">", "T"}[event], col, 12);
            if (!ghost && event <= 2) {
                p.setPen(QPen(C(255, 205, 140, 145), 1.4));
                for (int i = 0; i < 13; i++)
                    p.drawLine(pos + P(0, 7), pos + P((i - 6) * 4, 5 - abs(sin(i)) * 13));
            }
        }
    };
    auto trace = [&](Array path, double until, C color, bool ghost, int event) {
        if (path.isEmpty() || path.at(0).toArray().size() != 9)
            return;
        QPainterPath line;
        line.moveTo(map(path.first().toArray()));
        Array last = path.first().toArray();
        for (QJsonValue val : path) {
            Array f = val.toArray();
            double step = f[5].toDouble();
            if (step > until) {
                double prev = last[5].toDouble(), t = (until - prev) / (step - prev);
                for (int k = 0; k < 3; k++) {
                    double d = f[k].toDouble() - last[k].toDouble();
                    last[k] = last[k].toDouble() + t * (k == 2 ? std::remainder(d, 2 * pi) : d);
                }
                line.lineTo(map(last));
                event = 0;
                break;
            }
            last = f;
            line.lineTo(map(f));
        }
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(color, ghost ? 1.3 : 1.8));
        p.drawPath(line);
        rocket(last, ghost, event);
        if (!ghost) {
            label(p, 16, 25,
                  QString("ALT  %1 m     V/S  %2 m/s     FUEL  %3%")
                      .arg(last[1].toDouble(), 0, 'f', 1)
                      .arg(last[7].toDouble(), 0, 'f', 1)
                      .arg(qRound(last[8].toDouble() * 100 / c.fuel)),
                  text, 12);
        }
    };
    bool playback = desk->playing();
    if (!playback && desk->watch) {
        double instant =
            desk->watch->result ? desk->watch->n : std::max(0., desk->watch->n - 1 + desk->fraction / c.dt);
        trace(desk->evalFrames, instant, mint, false, desk->watch->result);
        label(p, 16, 46,
              QString("G  %1    X  %2    VX  %3    TILT  %4°")
                  .arg(desk->watch->g)
                  .arg(desk->watch->x, 0, 'f', 1)
                  .arg(desk->watch->u, 0, 'f', 1)
                  .arg(desk->watch->a * 180 / pi, 0, 'f', 1),
              muted);
    } else if (playback) {
        const auto &samples = desk->paths();
        const auto &view = desk->activeView();
        auto caption = [&](QString name, const Object &v) {
            auto prefix = desk->showingTest() ? "TEST " + name : name;
            auto generation = desk->showingTest() ? QString() : QString("   GEN %1").arg(v["gen"].toInt());
            return QString("%1   #%2%3    G %4")
                .arg(prefix)
                .arg(v["id"].toInteger())
                .arg(generation)
                .arg(v["gravity"].toDouble());
        };
        if (view.mode == 3 || samples.isEmpty()) {
            label(p, 20, 30,
                  view.mode == 3                             ? "VIEW OFF"
                  : desk->showingTest() && !desk->testWorker ? "NO RECORDINGS FOR THIS TEST"
                                                             : "WAITING FOR FIRST FLIGHTS",
                  text);
            return;
        }
        if (view.mode != 1) {
            int i = 0;
            for (QJsonValue v : samples) {
                int e = v["result"].toInt();
                p.setOpacity(.13 + .87 * (++i) / samples.size());
                trace(v["path"].toArray(), 1e9, e == 1 ? mint : orange, true, e);
            }
            p.setOpacity(1);
        }
        if (view.mode != 0 && !desk->replay.isEmpty()) {
            const Object &v = desk->replay;
            trace(v["path"].toArray(), desk->replayClock / c.dt, text, false, v["result"].toInt());
            label(p, 16, 46, caption(view.highlight ? "HIGHLIGHT" : "REPLAY", v), mint);
        } else {
            label(p, 16, 24, caption("LATEST", samples.last().toObject()), mint);
        }
    }
}
void Scope::graph(QPainter &p, double W, double H) {
    bool test = panel == 3;
    auto rows = test ? desk->trial.chart : desk->display["chart"].toArray();
    double lo = 0, hi = 1;
    for (QJsonValue r : rows) {
        lo = std::min(lo, r["mean"].toDouble());
        hi = std::max(hi, r["peak"].toDouble());
    }
    // A perfect landing rate should not hide a series of record scores.
    hi += (hi - lo) * .06;
    for (int i = 0; i < 5; i += (H < 85 ? 2 : 1)) {
        double y = 10 + (H - 32) * i / 4;
        p.setPen(C("#243248"));
        p.drawLine(P(37, y), P(W - 46, y));
        label(p, 1, y + 4, QString::number(100 - i * 25) + "%", muted, 10);
        if (!rows.isEmpty())
            label(p, W - 42, y + 4, QString::number(hi - i * (hi - lo) / 4, 'f', 0), muted, 10);
    }
    if (rows.isEmpty()) {
        label(p, 50, H * .45, test ? "Awaiting first batch" : "Awaiting first generation", muted);
        return;
    }
    int count = int(rows.size());
    for (QString key : {"mean", "peak", "rate"}) {
        C col = key == "rate" ? mint : key == "peak" ? orange : blue;
        QPainterPath plot;
        for (int i = 0; i < count; i++) {
            double v = rows.at(i)[key].toDouble();
            if (key != "rate")
                v = (v - lo) / (hi - lo);
            P pt(37 + (W - 86) * i / std::max(1, count - 1), 10 + (1 - v) * (H - 32));
            if (i)
                plot.lineTo(pt);
            else
                plot.moveTo(pt);
            if (i == count - 1) {
                p.setBrush(col);
                p.setPen(Qt::NoPen);
                p.drawEllipse(pt, 3., 3.);
            }
        }
        p.setPen(QPen(col, 1.6));
        p.setBrush(Qt::NoBrush);
        p.drawPath(plot);
    }
    QString key = test ? "batch" : "generation";
    label(p, 36, H - 4,
          (test ? "TEST BATCH " : "GENERATION ") + QString::number(rows.first()[key].toInteger()), muted, 10);
    if (count > 1)
        label(p, W - 92, H - 4, QString::number(rows.last()[key].toInteger()), muted, 10);
}
static QPointF nodeCenter(double W, double H, int columns, int l, int count, int n) {
    double spacing = std::min(28., std::max(1., H - 56) / std::max(1, count - 1));
    return {14 + (W - 28) * l / (columns - 1), H * .5 + (n - (count - 1) * .5) * spacing};
}

void Scope::selectNode(int column, int node) {
    if (hoverColumn != column || hoverNode != node) {
        hoverColumn = column;
        hoverNode = node;
        update();
    }
}

QJsonObject Scope::nodeInfo(double x, double y) {
    // Keep this order aligned with Flight::observe and Flight::step.
    static const QStringList inputs{
        "Altitude|Height above ground divided by world height.",
        "Horizontal offset|Distance from pad center in half-widths. Positive is right.",
        "Pad bearing|Angle toward the pad from straight down, divided by π.",
        "Bearing sine|Signed sideways component of the direction to the pad.",
        "Bearing cosine|Downward component of the direction to the pad.",
        "Fuel remaining|Fuel divided by tank capacity (minimum divisor 1).",
        "Elapsed steps|Fraction of the flight step budget used.",
        "Vertical velocity|Scaled climb speed. Negative means descending.",
        "Horizontal velocity|Scaled sideways speed. Positive means moving right.",
        "Tilt|Angle from upright divided by π. Positive leans right.",
        "Speed|Combined horizontal and vertical speed, scaled.",
        "Spin|Scaled angular velocity. Positive turns clockwise.",
        "Pad distance|Straight-line distance to pad center divided by the world diagonal."};
    static const QStringList outputs{
        "Thrust|−1 requests no thrust, 0 half and +1 full. Available fuel limits power.",
        "Steering|−1 turns left, +1 turns right. Zero adds no turn."};
    const auto &layers = desk->session.model.actor;
    int last = int(layers.size());
    if (width() < 40 || height() < 40 || !last) {
        clearNode();
        return {};
    }
    // Invert the same column and channel-major ordering used by network().
    int column = std::clamp(qRound((x - 14) * last / (width() - 28)), 0, last);
    int count = column ? layers[column - 1].outputs : 13;
    auto center = [&](int i) { return nodeCenter(width(), height(), last + 1, column, count, i); };
    double closest = 11;
    int hit = -1;
    if (std::abs(x - center(0).x()) <= 11) {
        for (int i = 0; i < count; ++i) {
            double distance = std::abs(y - center(i).y());
            if (distance < closest) {
                hit = i;
                closest = distance;
            }
        }
    }
    if (hit < 0) {
        clearNode();
        return {};
    }
    selectNode(column, hit);
    if (!column || column == last) {
        bool input = !column;
        QString details = (input ? inputs : outputs).at(hit);
        QString value;
        if (!desk->playing() && desk->sampled)
            value = (input ? "Normalized input   " : "Actor command   ") +
                    QString::number(input ? desk->lastInput[hit] : desk->lastAction[hit], 'f', 3);
        return {{"title", QString("%1 %2   ·   ").arg(input ? "Input" : "Output").arg(hit + 1) +
                              details.section('|', 0, 0)},
                {"description", details.section('|', 1)},
                {"value", value}};
    }

    const auto &l = layers[column - 1];
    static const QStringList names{"ReLU", "Tanh", "ELU", "Leaky ReLU", "SELU", "Identity"};
    auto activation = names.value(functions.indexOf(l.activation));
    if (l.kind == "dense") {
        return {
            {"title", QString("Dense   ·   Layer %1").arg(column)},
            {"description",
             QString(
                 "Node %1 of %2 receives all %3 values from the preceding layer, each with its own weight.")
                 .arg(hit + 1)
                 .arg(l.outputs)
                 .arg(l.inputs)},
            {"value", QString("%1   ·   %2 weights + bias").arg(activation).arg(l.inputs)}};
    }

    int channel = hit / l.positions(), position = hit % l.positions();
    int stride = l.pool() ? l.kernel : 1;
    int start = position * stride;
    // Walk the receptive field back through valid convolutions and non-overlapping pools.
    int lo = position, hi = position;
    for (int i = column - 1; i >= 0; --i) {
        const auto &prior = layers[i];
        int step = prior.pool() ? prior.kernel : 1;
        lo *= step;
        hi = hi * step + prior.kernel - 1;
    }
    QStringList sensors;
    for (int i = lo; i <= hi; ++i)
        sensors << inputs[i].section('|', 0, 0);
    auto range = [](int first, int end) {
        return first == end ? QString::number(first + 1) : QString("%1–%2").arg(first + 1).arg(end + 1);
    };
    QString type = l.pool() ? (l.kind == "max" ? "Max pool" : "Avg pool") : "Conv 1D";
    QString source = l.pool()        ? QString("Channel %1").arg(channel + 1)
                     : l.span() == 1 ? QString("1 channel")
                                     : QString("All %1 channels").arg(l.span());
    return {
        {"title", QString("%1   ·   Layer %2").arg(type).arg(column)},
        {"channels", l.channels},
        {"positions", l.positions()},
        {"channel", channel},
        {"position", position},
        {"selection", QString("%1 %2 of %3    ·    Position %4 of %5")
                          .arg(l.pool() ? "Channel" : "Filter")
                          .arg(channel + 1)
                          .arg(l.channels)
                          .arg(position + 1)
                          .arg(l.positions())},
        {"operation", QString("%1 %2   ·   Stride %3   ·   %4")
                          .arg(l.pool() ? "Window" : "Kernel")
                          .arg(l.kernel)
                          .arg(stride)
                          .arg(l.pool() ? (l.kind == "max" ? "Maximum" : "Mean") : activation)},
        {"source", QString("%1   ·   Positions %2").arg(source).arg(range(start, start + l.kernel - 1))},
        {"sensors", QString("Sensors %1%2")
                        .arg(range(lo, hi))
                        .arg(sensors.size() <= 3 ? "   ·   " + sensors.join(", ")
                                                 : "   ·   " + sensors.first() + " to " + sensors.last())}};
}

void Scope::network(QPainter &p, double W, double H) {
    QJsonValue net = desk->display.value("network");
    Array sizes = net["sizes"].toArray(), links = net["links"].toArray();
    if (sizes.isEmpty())
        return;
    auto node = [&](int l, int n) { return nodeCenter(W, H, int(sizes.size()), l, sizes.at(l).toInt(), n); };
    for (int l = 0; l < links.size(); l++) {
        auto w = links.at(l).toArray();
        auto &spec = desk->session.model.actor.at(l);
        if (spec.pool()) {
            p.setPen(QPen(C(145, 166, 205, 96), .85, Qt::DashLine));
            for (int j = 0; j < spec.outputs; ++j)
                for (int k = 0; k < spec.kernel; ++k)
                    p.drawLine(node(l, (j / spec.positions()) * spec.length +
                                           (j % spec.positions()) * spec.kernel + k),
                               node(l + 1, j));
            continue;
        }
        double scale = .0001;
        for (auto v : w)
            scale = std::max(scale, abs(v.toDouble()));
        for (int j = 0; j < w.size(); j++) {
            double v = w.at(j).toDouble(), t = abs(v) / scale;
            if (w.size() > 3000 && t < .72)
                continue;
            C line = v >= 0 ? mint : C("#ff8369");
            line.setAlphaF(.028 + .54 * t * t);
            p.setPen(QPen(line, .45 + t * .85));
            int offset = j % spec.fan();
            int source = (offset / spec.kernel) * spec.length + offset % spec.kernel;
            for (int t = 0; t < spec.positions(); ++t)
                p.drawLine(node(l, source + t), node(l + 1, (j / spec.fan()) * spec.positions() + t));
        }
    }
    // Highlight only the incoming window, including every contributing channel.
    bool selected = hoverColumn >= 0 && hoverColumn < sizes.size() && hoverNode >= 0 &&
                    hoverNode < sizes.at(hoverColumn).toInt();
    if (selected && hoverColumn > 0 && hoverColumn < sizes.size() - 1) {
        auto &l = desk->session.model.actor[hoverColumn - 1];
        int channel = hoverNode / l.positions();
        int start = (hoverNode % l.positions()) * (l.pool() ? l.kernel : 1);
        p.setPen(QPen(C(255, 187, 105, l.fan() > 48 ? 75 : 215), 1.25));
        for (int i = 0; i < l.span(); ++i) {
            if (l.pool() && i != channel)
                continue;
            for (int k = 0; k < l.kernel; ++k)
                p.drawLine(node(hoverColumn - 1, i * l.length + start + k), node(hoverColumn, hoverNode));
        }
    }
    for (int l = 0; l < sizes.size(); l++) {
        int n = sizes.at(l).toInt();
        label(p, node(l, 0).x() - 6, 13, QString::number(n), muted);
        double r = std::clamp(.35 * (H - 56) / n, .6, 4.);
        for (int j = 0; j < n; j++) {
            p.setPen(QPen(l == 0 ? blue : mint, 1.2));
            p.setBrush(l == sizes.size() - 1 ? mint : C("#183145"));
            p.drawEllipse(node(l, j), r, r);
        }
    }
    if (selected) {
        p.setPen(QPen(orange, 1.5));
        p.setBrush(C("#30263a"));
        p.drawEllipse(node(hoverColumn, hoverNode), 5.5, 5.5);
        p.setBrush(orange);
        p.drawEllipse(node(hoverColumn, hoverNode), 1.8, 1.8);
    }
}
