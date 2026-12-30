#include "include/configs/outbounds/extracore.h"

#include <QJsonArray>
#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

#include "include/configs/ParseDiagnostics.h"
#include "include/database/SettingsRepo.h"
#include "include/global/Configs.hpp"
#include "include/global/Utils.hpp"

namespace Configs {
    namespace {
        QByteArray decodeSsrBase64(QString input) {
            input = input.trimmed();
            if (input.isEmpty()) return {};
            input.replace('-', '+').replace('_', '/');
            while (input.size() % 4 != 0) input.append('=');
            return DecodeB64IfValid(input);
        }

        int defaultExtraCoreSocksPort() {
            if (dataManager == nullptr || dataManager->settingsRepo == nullptr) return 10810;
            const int port = dataManager->settingsRepo->extra_core_socks_port;
            return port > 0 && port <= 65535 ? port : 10810;
        }

        QString quoteShlexArg(QString value) {
            value.replace('\\', QStringLiteral("\\\\"));
            value.replace('"', QStringLiteral("\\\""));
            return QStringLiteral("\"") + value + QStringLiteral("\"");
        }

        QString escapeTomlString(QString value) {
            value.replace('\\', QStringLiteral("\\\\"));
            value.replace('"', QStringLiteral("\\\""));
            return value;
        }

        bool splitHostPort(const QString &text, QString &hostOut, int &portOut) {
            const QString s = text.trimmed();
            if (s.isEmpty()) return false;
            QString host;
            QString portStr;
            if (s.startsWith('[')) {
                const qsizetype close = s.indexOf(']');
                if (close <= 1 || close + 2 >= s.size() || s[close + 1] != ':') return false;
                host = s.mid(1, close - 1).trimmed();
                portStr = s.mid(close + 2).trimmed();
            } else {
                const qsizetype colon = s.lastIndexOf(':');
                if (colon <= 0 || colon + 1 >= s.size() || s.indexOf(':') != colon) return false;
                host = s.left(colon).trimmed();
                portStr = s.mid(colon + 1).trimmed();
            }
            bool ok = false;
            const int port = portStr.toInt(&ok);
            if (host.isEmpty() || !ok || port <= 0 || port > 65535) return false;
            hostOut = host;
            portOut = port;
            return true;
        }

        QString extractTsubasaLinkFromToml(const QString &toml) {
            static const QRegularExpression re(QStringLiteral("tsubasa://[^\\s\"']+"),
                                               QRegularExpression::CaseInsensitiveOption);
            const auto match = re.match(toml);
            return match.hasMatch() ? match.captured(0).trimmed() : QString();
        }
    } // namespace

    bool extracore::ParseFromJson(const QJsonObject &object) {
        if (object.isEmpty()) return false;
        if (object.contains("name")) name = object["name"].toString();
        if (object.contains("server")) server = object["server"].toString();
        if (object.contains("server_port")) server_port = object["server_port"].toInt();
        if (object.contains("socks_address")) socksAddress = object["socks_address"].toString();
        if (object.contains("socks_port")) socksPort = object["socks_port"].toInt();
        if (object.contains("extra_core_path")) extraCorePath = object["extra_core_path"].toString();
        if (object.contains("extra_core_args")) extraCoreArgs = object["extra_core_args"].toString();
        if (object.contains("extra_core_conf")) extraCoreConf = object["extra_core_conf"].toString();
        if (object.contains("extra_core_preset")) extraCorePreset = object["extra_core_preset"].toString().trimmed();
        if (object.contains("goflyway_key")) goflywayKey = object["goflyway_key"].toString();
        if (object.contains("goflyway_mode")) {
            const QString mode = object["goflyway_mode"].toString().trimmed().toLower();
            goflywayMode = (mode == QLatin1String("cf")) ? QStringLiteral("cf") : QStringLiteral("http");
        }
        if (object.contains("yamabiko_link")) yamabikoShareLink = object["yamabiko_link"].toString().trimmed();
        if (object.contains("no_logs")) noLogs = object["no_logs"].toBool();
        return true;
    }

    QJsonObject extracore::ExportToJson() {
        QJsonObject object;
        object["name"] = name;
        object["type"] = "extracore";
        if (!server.isEmpty()) object["server"] = server;
        if (server_port > 0) object["server_port"] = server_port;
        object["socks_address"] = socksAddress;
        object["socks_port"] = socksPort;
        object["extra_core_path"] = extraCorePath;
        object["extra_core_args"] = extraCoreArgs;
        object["extra_core_conf"] = extraCoreConf;
        if (!extraCorePreset.isEmpty()) object["extra_core_preset"] = extraCorePreset;
        if (extraCorePreset == QLatin1String("goflyway") || !goflywayKey.isEmpty()) {
            object["goflyway_key"] = goflywayKey;
            object["goflyway_mode"] = (goflywayMode == QLatin1String("cf")) ? QStringLiteral("cf") : QStringLiteral("http");
        }
        if (!yamabikoShareLink.isEmpty()) object["yamabiko_link"] = yamabikoShareLink;
        object["no_logs"] = noLogs;
        return object;
    }

    QString extracore::DisplayAddress() {
        if (!server.isEmpty()) return ::DisplayAddress(server, server_port);
        return {};
    }

    QString extracore::DisplayType() {
        if (extraCorePreset == QLatin1String("ssr")) return QObject::tr("Extra Core (SSR)");
        if (extraCorePreset == QLatin1String("goflyway")) return QObject::tr("Extra Core (Goflyway)");
        if (extraCorePreset == QLatin1String("juicity")) return QObject::tr("Extra Core (Juicity)");
        if (extraCorePreset == QLatin1String("yamabiko")) return QObject::tr("Extra Core (Yamabiko)");
        return QObject::tr("Extra Core");
    }

    QJsonObject extracore::ExportIdentity() {
        QJsonObject object = ExportToJson();
        object.remove("name");
        return object;
    }

    QString extracore::ResolvedExtraCorePath() const {
        if (!extraCorePath.trimmed().isEmpty()) return extraCorePath.trimmed();
        if (dataManager == nullptr || dataManager->settingsRepo == nullptr) return {};
        if (extraCorePreset == QLatin1String("ssr")) return dataManager->settingsRepo->extra_core_ssr_path.trimmed();
        if (extraCorePreset == QLatin1String("goflyway")) return dataManager->settingsRepo->extra_core_goflyway_path.trimmed();
        if (extraCorePreset == QLatin1String("juicity")) return dataManager->settingsRepo->extra_core_juicity_path.trimmed();
        if (extraCorePreset == QLatin1String("yamabiko")) return dataManager->settingsRepo->extra_core_yamabiko_path.trimmed();
        return {};
    }

    QString extracore::MissingCorePathError() const {
        if (extraCorePreset == QLatin1String("ssr")) {
            return QCoreApplication::translate("Validation", "SSR core executable is not set. Set SSR Core Path in Settings > Core, or set Core path in this profile.");
        }
        if (extraCorePreset == QLatin1String("goflyway")) {
            return QCoreApplication::translate("Validation", "Goflyway core executable is not set. Set Goflyway Core Path in Settings > Core, or set Core path in this profile.");
        }
        if (extraCorePreset == QLatin1String("juicity")) {
            return QCoreApplication::translate("Validation", "Juicity core executable is not set. Set Juicity Core Path in Settings > Core, or set Core path in this profile.");
        }
        if (extraCorePreset == QLatin1String("yamabiko")) {
            return QCoreApplication::translate("Validation", "Yamabiko core executable is not set. Set Yamabiko Core Path in Settings > Core, or set Core path in this profile.");
        }
        return QCoreApplication::translate("Validation", "Extra core executable path is empty.");
    }

    QString extracore::BuildGoflywayArgs() const {
        QString upstream = ::DisplayAddress(server.trimmed(), server_port);
        if (goflywayMode == QLatin1String("cf")) upstream.prepend(QStringLiteral("cf://"));
        return QStringLiteral("-up=%1 -k=%2 -l=%3")
            .arg(quoteShlexArg(upstream),
                 quoteShlexArg(goflywayKey),
                 quoteShlexArg(QStringLiteral("%socks_addr%:%socks_port%")));
    }

    QString extracore::ExpandPlaceholders(QString text) const {
        text.replace(QStringLiteral("%socks_port%"), QString::number(socksPort));
        text.replace(QStringLiteral("%socks_addr%"), socksAddress);
        if (!server.isEmpty()) text.replace(QStringLiteral("%server_addr%"), server);
        if (server_port > 0) text.replace(QStringLiteral("%server_port%"), QString::number(server_port));
        return text;
    }

    bool extracore::TryParseJuicityLink(const QString &link) {
        const QUrl url(link.trimmed());
        if (!url.isValid() || url.scheme().compare(QLatin1String("juicity"), Qt::CaseInsensitive) != 0) return false;

        const QString uuid = QUrl::fromPercentEncoding(url.userName().toUtf8()).trimmed();
        const QString password = QUrl::fromPercentEncoding(url.password().toUtf8());
        const QString host = url.host().trimmed();
        const int port = url.port(443) > 0 ? url.port(443) : 443;
        if (uuid.isEmpty() || host.isEmpty()) return false;

        const QUrlQuery query(url.query());
        QString sni = query.queryItemValue(QStringLiteral("sni"), QUrl::FullyDecoded).trimmed();
        if (sni.isEmpty() && !IsIpAddress(host)) sni = host;

        const auto isTruthy = [](const QString &v) {
            return v == QLatin1String("1") || v.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
        };
        const bool allowInsecure = isTruthy(query.queryItemValue(QStringLiteral("allow_insecure"), QUrl::FullyDecoded).trimmed()) ||
                                   isTruthy(query.queryItemValue(QStringLiteral("insecure"), QUrl::FullyDecoded).trimmed());

        QString congestionControl = query.queryItemValue(QStringLiteral("congestion_control"), QUrl::FullyDecoded).trimmed();
        if (congestionControl.isEmpty()) congestionControl = QStringLiteral("bbr");
        const QString pinned = query.queryItemValue(QStringLiteral("pinned_certchain_sha256"), QUrl::FullyDecoded).trimmed();

        name = url.fragment(QUrl::FullyDecoded).trimmed();
        server = host;
        server_port = port;
        socksAddress = QStringLiteral("127.0.0.1");
        socksPort = defaultExtraCoreSocksPort();
        extraCorePreset = QStringLiteral("juicity");
        extraCorePath.clear();
        extraCoreArgs = QStringLiteral("run -c %s");

        QJsonObject conf{
            {"listen", QStringLiteral("%socks_addr%:%socks_port%")},
            {"server", ::DisplayAddress(host, port)},
            {"uuid", uuid},
            {"password", password},
            {"allow_insecure", allowInsecure},
            {"congestion_control", congestionControl},
            {"log_level", QStringLiteral("info")},
        };
        if (!sni.isEmpty()) conf["sni"] = sni;
        if (!pinned.isEmpty()) conf["pinned_certchain_sha256"] = pinned;
        extraCoreConf = QJsonObject2QString(conf, false);
        return true;
    }

    bool extracore::TryParseGoflywayLink(const QString &link) {
        const QUrl url(link.trimmed());
        if (!url.isValid() || url.scheme().compare(QLatin1String("goflyway"), Qt::CaseInsensitive) != 0) {
            ParseDiag::Error("server", url.isValid()
                ? QCoreApplication::translate("Validation", "Invalid goflyway:// link.")
                : url.errorString());
            return false;
        }

        const QString user = QUrl::fromPercentEncoding(url.userName().toUtf8());
        const QString pass = QUrl::fromPercentEncoding(url.password().toUtf8());
        const QString key = (pass.isEmpty() ? user : user + u':' + pass).trimmed();
        const QString host = url.host().trimmed();
        const int port = url.port();

        if (key.isEmpty()) {
            ParseDiag::Error("goflyway_key", QCoreApplication::translate("Validation", "The goflyway password is missing."));
            return false;
        }
        if (host.isEmpty()) {
            ParseDiag::Error("server", QCoreApplication::translate("Validation", "The server address is missing."));
            return false;
        }
        if (port <= 0 || port > 65535) {
            ParseDiag::Error("server_port", QCoreApplication::translate("Validation", "The server port is missing."));
            return false;
        }

        const QUrlQuery query(url.query());
        const QString rawMode = query.queryItemValue(QStringLiteral("mode"), QUrl::FullyDecoded).trimmed().toLower();
        if (!rawMode.isEmpty() && rawMode != QLatin1String("http") && rawMode != QLatin1String("cf")) {
            ParseDiag::Error("goflyway_mode", QCoreApplication::translate("Validation", "Unsupported Goflyway mode \"%1\". Use http or cf.").arg(rawMode));
            return false;
        }

        name = url.fragment(QUrl::FullyDecoded).trimmed();
        server = host;
        server_port = port;
        socksAddress = QStringLiteral("127.0.0.1");
        socksPort = defaultExtraCoreSocksPort();
        extraCorePreset = QStringLiteral("goflyway");
        goflywayKey = key;
        goflywayMode = (rawMode == QLatin1String("cf")) ? QStringLiteral("cf") : QStringLiteral("http");
        extraCorePath.clear();
        extraCoreConf.clear();
        extraCoreArgs = BuildGoflywayArgs();
        return true;
    }

    bool extracore::TryParseSsrLink(const QString &link) {
        QString body = link.trimmed();
        if (!body.startsWith(QLatin1String("ssr://"), Qt::CaseInsensitive)) return false;
        body = body.mid(6);

        QString fallbackName;
        if (const auto frag = body.indexOf('#'); frag != -1) {
            fallbackName = QUrl::fromPercentEncoding(body.mid(frag + 1).toUtf8()).trimmed();
            body = body.left(frag);
        }

        const QString decoded = QString::fromUtf8(decodeSsrBase64(body));
        if (decoded.isEmpty()) return false;

        QString mainPart = decoded;
        QString queryPart;
        if (const auto qIdx = decoded.indexOf(QStringLiteral("/?")); qIdx != -1) {
            mainPart = decoded.left(qIdx);
            queryPart = decoded.mid(qIdx + 2);
        } else if (const auto qChar = decoded.indexOf('?'); qChar != -1) {
            mainPart = decoded.left(qChar);
            queryPart = decoded.mid(qChar + 1);
        }

        // Split the trailing 5 colon-separated fields from the right so IPv6 hosts remain intact.
        QStringList tail;
        tail.reserve(5);
        qsizetype cursor = mainPart.size();
        for (int i = 0; i < 5; ++i) {
            const qsizetype colon = mainPart.lastIndexOf(':', cursor - 1);
            if (colon < 0) return false;
            tail.prepend(mainPart.mid(colon + 1, cursor - colon - 1));
            cursor = colon;
        }
        QString host = mainPart.left(cursor).trimmed();
        if (host.startsWith('[') && host.endsWith(']')) host = host.mid(1, host.size() - 2);

        bool portOk = false;
        const int port = tail[0].toInt(&portOk);
        const QString &protocol = tail[1];
        const QString &method = tail[2];
        const QString &obfs = tail[3];
        const QString password = QString::fromUtf8(decodeSsrBase64(tail[4]));
        if (host.isEmpty() || !portOk || port <= 0 || port > 65535 || protocol.isEmpty() || method.isEmpty() || obfs.isEmpty()) {
            return false;
        }

        const QUrlQuery query(queryPart);
        const QString obfsParam = QString::fromUtf8(decodeSsrBase64(query.queryItemValue(QStringLiteral("obfsparam"))));
        const QString protocolParam = QString::fromUtf8(decodeSsrBase64(query.queryItemValue(QStringLiteral("protoparam"))));
        const QString remarks = QString::fromUtf8(decodeSsrBase64(query.queryItemValue(QStringLiteral("remarks")))).trimmed();

        name = !remarks.isEmpty() ? remarks : fallbackName;
        server = host;
        server_port = port;
        socksAddress = QStringLiteral("127.0.0.1");
        socksPort = defaultExtraCoreSocksPort();
        extraCorePreset = QStringLiteral("ssr");
        extraCorePath.clear();
        extraCoreArgs = QStringLiteral("-f %s");

        QJsonObject proxy{
            {"name", QStringLiteral("ssr")},
            {"type", QStringLiteral("ssr")},
            {"server", host},
            {"port", port},
            {"cipher", method},
            {"password", password},
            {"obfs", obfs},
            {"obfs-param", obfsParam},
            {"protocol", protocol},
            {"protocol-param", protocolParam},
            {"udp", true},
        };
        QJsonObject conf{
            {"socks-port", socksPort},
            {"bind-address", socksAddress},
            {"allow-lan", false},
            {"mode", QStringLiteral("rule")},
            {"log-level", QStringLiteral("info")},
            {"profile", QJsonObject{{"store-selected", false}}},
            {"proxies", QJsonArray{proxy}},
            {"proxy-groups", QJsonArray{QJsonObject{
                {"name", QStringLiteral("PROXY")},
                {"type", QStringLiteral("select")},
                {"proxies", QJsonArray{QStringLiteral("ssr")}},
            }}},
            {"rules", QJsonArray{QStringLiteral("MATCH,PROXY")}},
        };
        extraCoreConf = QJsonObject2QString(conf, false);
        return true;
    }

    bool extracore::TryParseTsubasaLink(const QString &link) {
        const QString trimmedLink = link.trimmed();
        const QUrl url(trimmedLink);
        if (!url.isValid() || url.scheme().compare(QLatin1String("tsubasa"), Qt::CaseInsensitive) != 0) {
            ParseDiag::Error("server", url.isValid()
                ? QCoreApplication::translate("Validation", "Invalid tsubasa:// link.")
                : url.errorString());
            return false;
        }

        const QString host = url.host().trimmed();
        const int port = url.port();
        if (host.isEmpty()) {
            ParseDiag::Error("server", QCoreApplication::translate("Validation", "The server address is missing."));
            return false;
        }
        if (port <= 0 || port > 65535) {
            ParseDiag::Error("server_port", QCoreApplication::translate("Validation", "The server port is missing."));
            return false;
        }

        const QUrlQuery query(url.query());
        QString transport = query.queryItemValue(QStringLiteral("transport"), QUrl::FullyDecoded).trimmed().toLower();
        if (transport.isEmpty()) transport = QStringLiteral("udp");
        if (transport != QLatin1String("udp") && transport != QLatin1String("tcp") &&
            transport != QLatin1String("faketcp") && transport != QLatin1String("faketcp-auto")) {
            ParseDiag::Error("transport", QCoreApplication::translate("Validation", "Unsupported tsubasa transport \"%1\".").arg(transport));
            return false;
        }

        const QString obfs = query.queryItemValue(QStringLiteral("obfs"), QUrl::FullyDecoded).trimmed().toLower();
        if (!obfs.isEmpty() && obfs != QLatin1String("none") && obfs != QLatin1String("tls")) {
            ParseDiag::Error("obfs", QCoreApplication::translate("Validation", "Unsupported tsubasa obfs \"%1\".").arg(obfs));
            return false;
        }
        const bool obfsOn = !obfs.isEmpty() && obfs != QLatin1String("none");

        QString look = query.queryItemValue(QStringLiteral("look"), QUrl::FullyDecoded).trimmed().toLower();
        if (transport == QLatin1String("tcp")) {
            transport = QStringLiteral("udp");
            if (look == QLatin1String("tls")) look = QStringLiteral("quic");
        }
        if (!look.isEmpty()) {
            if (look != QLatin1String("quic") && look != QLatin1String("tls")) {
                ParseDiag::Error("look", QCoreApplication::translate("Validation", "Unsupported tsubasa look \"%1\".").arg(look));
                return false;
            }
            const bool lookTransportOk = (look == QLatin1String("quic") && (transport == QLatin1String("udp") || transport == QLatin1String("faketcp-auto"))) ||
                                         (look == QLatin1String("tls") && transport == QLatin1String("faketcp"));
            if (!lookTransportOk) {
                ParseDiag::Error("look", QCoreApplication::translate("Validation", "Incompatible tsubasa look \"%1\" and transport \"%2\".").arg(look, transport));
                return false;
            }
            if (obfsOn) {
                ParseDiag::Error("obfs", QCoreApplication::translate("Validation", "tsubasa look \"%1\" cannot be combined with obfs.").arg(look));
                return false;
            }
        }

        const QString fragment = url.fragment(QUrl::FullyDecoded).trimmed();
        name = !fragment.isEmpty() ? fragment : ::DisplayAddress(host, port);
        server = host;
        server_port = port;
        socksAddress = QStringLiteral("127.0.0.1");
        socksPort = defaultExtraCoreSocksPort();
        extraCorePreset = QStringLiteral("yamabiko");
        extraCorePath.clear();
        extraCoreArgs = QStringLiteral("-config %s");
        yamabikoShareLink = trimmedLink;
        extraCoreConf = QStringLiteral(
            "# yamabiko proxy configuration for Throne\n"
            "mode = \"proxy\"\n"
            "socks-listen = \"%socks_addr%:%socks_port%\"\n"
            "nodes = [\"%1\"]\n\n"
            "[fec]\n"
            "enabled = true\n")
            .arg(escapeTomlString(trimmedLink));
        return true;
    }

    void extracore::SyncYamabikoFromConfig() {
        const QString link = extractTsubasaLinkFromToml(extraCoreConf);
        if (!link.isEmpty()) {
            yamabikoShareLink = link;
            const QUrl url(link);
            if (url.isValid() && !url.host().trimmed().isEmpty() && url.port() > 0 && url.port() <= 65535) {
                server = url.host().trimmed();
                server_port = url.port();
                return;
            }
        } else {
            yamabikoShareLink.clear();
        }

        // Fall back to `exits = ["name=host:port"]` or `exits = ["host:port"]` in manual TOML configs.
        static const QRegularExpression exitsRe(QStringLiteral("(?m)^\\s*exits\\s*=\\s*\\[([^\\]]*)\\]"));
        if (const auto match = exitsRe.match(extraCoreConf); match.hasMatch()) {
            static const QRegularExpression itemRe(QStringLiteral("\"([^\"]+)\"|'([^']+)'"));
            const auto itemMatch = itemRe.match(match.captured(1));
            if (itemMatch.hasMatch()) {
                QString entry = itemMatch.captured(1).isEmpty() ? itemMatch.captured(2) : itemMatch.captured(1);
                if (const qsizetype eq = entry.indexOf('='); eq != -1) entry = entry.mid(eq + 1);
                QString h;
                int p = 0;
                if (splitHostPort(entry, h, p)) {
                    server = h;
                    server_port = p;
                }
            }
        }
    }

    QString extracore::DefaultYamabikoConfig() {
        return QStringLiteral(
            "# yamabiko proxy configuration for Throne\n"
            "# Requires `streams = true` (-streams) on the tsubasa-tun server.\n"
            "mode = \"proxy\"\n"
            "socks-listen = \"%socks_addr%:%socks_port%\"\n\n"
            "# Option 1: Paste a tsubasa:// share-link generated by `tsubasa-tun -link`\n"
            "nodes = [\"tsubasa://PASSWORD@example.com:15300?obfs=tls#Yamabiko\"]\n\n"
            "# Option 2: Or configure password and exits manually instead of `nodes`\n"
            "# password = \"a-long-random-secret\"\n"
            "# exits = [\"home=example.com:15300\"]\n"
            "# [obfs]\n"
            "# enabled = true\n\n"
            "[fec]\n"
            "enabled = true\n");
    }

    QString extracore::ExportToLink() {
        if (extraCorePreset == QLatin1String("yamabiko")) {
            const QString fromConf = extractTsubasaLinkFromToml(extraCoreConf);
            return !fromConf.isEmpty() ? fromConf : yamabikoShareLink;
        }
        if (extraCorePreset != QLatin1String("goflyway")) return {};
        QUrl url;
        url.setScheme(QStringLiteral("goflyway"));
        url.setUserName(goflywayKey);
        url.setHost(server.trimmed());
        if (server_port > 0) url.setPort(server_port);
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("mode"),
                           goflywayMode == QLatin1String("cf") ? QStringLiteral("cf") : QStringLiteral("http"));
        url.setQuery(query);
        if (!name.trimmed().isEmpty()) url.setFragment(name.trimmed());
        return url.toString(QUrl::FullyEncoded);
    }

    void extracore::Validate(Validation::Issues &issues) {
        outbound::Validate(issues);
        const auto report = [&issues](const QString &field, const QString &message, const QString &value = {}) {
            if (!message.isEmpty()) issues << Validation::Issue{Validation::Severity::Error, field, message, value};
        };
        report("socks_address", Validation::Host(socksAddress), socksAddress);
        report("socks_port", Validation::Port(QString::number(socksPort)), QString::number(socksPort));
        if (ResolvedExtraCorePath().isEmpty()) {
            if (extraCorePreset.isEmpty()) {
                report("extra_core_path", Validation::Required(extraCorePath));
            } else {
                issues << Validation::Issue{Validation::Severity::Warning, QStringLiteral("extra_core_path"), MissingCorePathError(), {}};
            }
        }
        if (extraCorePreset == QLatin1String("goflyway")) {
            report("server", Validation::Host(server), server);
            report("server_port", Validation::Port(QString::number(server_port)), QString::number(server_port));
            report("goflyway_key", Validation::Required(goflywayKey));
        }
        report("extra_core_args", Checks::ExtraCoreArgs(extraCoreArgs));
        report("extra_core_conf", Checks::ExtraCoreConfigArg(extraCoreArgs, extraCoreConf));
    }
} // namespace Configs
