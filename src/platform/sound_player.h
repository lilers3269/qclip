#pragma once

#include <QByteArray>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <cmath>

namespace qclip {

class SoundPlayer {
public:
    enum class Tone {
        Copy,
        Capture
    };

    static void play(Tone tone)
    {
        const QString wavPath = ensureWavFile(tone);
        if (wavPath.isEmpty()) return;

        // Fire-and-forget via paplay (PulseAudio/PipeWire) or aplay (ALSA)
        if (!QStandardPaths::findExecutable("paplay").isEmpty()) {
            QProcess::startDetached("paplay", {wavPath});
        } else if (!QStandardPaths::findExecutable("aplay").isEmpty()) {
            QProcess::startDetached("aplay", {"-q", wavPath});
        }
    }

private:
    static QString ensureWavFile(Tone tone)
    {
        const QString name = (tone == Tone::Copy) ? "qclip_copy_v1.wav" : "qclip_cap_v1.wav";
        const QString path = QDir::tempPath() + "/" + name;
        if (QFileInfo::exists(path)) {
            return path;
        }

        const int sampleRate = 22050;
        const int durationMs = (tone == Tone::Copy) ? 55 : 40;
        const int numSamples = (sampleRate * durationMs) / 1000;
        const double freq1 = (tone == Tone::Copy) ? 880.0 : 660.0;
        const double freq2 = (tone == Tone::Copy) ? 1318.5 : 880.0;
        constexpr double kPi = 3.14159265358979323846;

        QByteArray pcm;
        pcm.reserve(numSamples * 2);
        QDataStream ps(&pcm, QIODevice::WriteOnly);
        ps.setByteOrder(QDataStream::LittleEndian);

        for (int i = 0; i < numSamples; ++i) {
            const double t = static_cast<double>(i) / sampleRate;
            const double progress = static_cast<double>(i) / numSamples;
            // Smooth Hann-like envelope so there are zero audio clicks
            const double env = std::sin(kPi * progress) * (1.0 - 0.35 * progress);
            const double freq = freq1 + (freq2 - freq1) * progress;
            const double sample = std::sin(2.0 * kPi * freq * t) * env * 0.24;
            ps << static_cast<qint16>(sample * 32767.0);
        }

        QByteArray wav;
        QDataStream ws(&wav, QIODevice::WriteOnly);
        ws.setByteOrder(QDataStream::LittleEndian);
        const quint32 dataSize = static_cast<quint32>(pcm.size());
        ws.writeRawData("RIFF", 4);
        ws << static_cast<quint32>(36 + dataSize);
        ws.writeRawData("WAVE", 4);
        ws.writeRawData("fmt ", 4);
        ws << static_cast<quint32>(16);        // PCM chunk size
        ws << static_cast<quint16>(1);         // PCM format
        ws << static_cast<quint16>(1);         // Mono
        ws << static_cast<quint32>(sampleRate);
        ws << static_cast<quint32>(sampleRate * 2);
        ws << static_cast<quint16>(2);         // Block align
        ws << static_cast<quint16>(16);        // Bits per sample
        ws.writeRawData("data", 4);
        ws << dataSize;
        wav.append(pcm);

        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            f.write(wav);
            f.close();
            return path;
        }
        return QString();
    }
};

} // namespace qclip
