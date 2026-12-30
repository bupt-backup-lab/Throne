#pragma once
#include <QCoreApplication>
#include "include/configs/common/Outbound.h"

namespace Configs
{
    namespace Checks {
        // google/shlex Split, as ThroneCore reads the arguments: quotes must close and a backslash needs a character after it.
        inline QString ExtraCoreArgs(const QString &text)
        {
            enum { Start, Word, Escape, Single, Double, DoubleEscape, Comment } state = Start;
            for (const QChar c : text) {
                switch (state) {
                    case Start:
                        if (c == '#') state = Comment;
                        else if (c.isSpace()) break;
                        else if (c == '\'') state = Single;
                        else if (c == '"') state = Double;
                        else if (c == '\\') state = Escape;
                        else state = Word;
                        break;
                    case Word:
                        if (c.isSpace()) state = Start;
                        else if (c == '\'') state = Single;
                        else if (c == '"') state = Double;
                        else if (c == '\\') state = Escape;
                        break;
                    case Escape: state = Word; break;
                    case Single:
                        if (c == '\'') state = Word;
                        break;
                    case Double:
                        if (c == '"') state = Word;
                        else if (c == '\\') state = DoubleEscape;
                        break;
                    case DoubleEscape: state = Double; break;
                    case Comment:
                        if (c == '\n') state = Start;
                        break;
                }
            }
            if (state == Single || state == Double || state == DoubleEscape) {
                return QCoreApplication::translate("Validation", "A quote is not closed; end it with the same quote mark.");
            }
            if (state == Escape) return QCoreApplication::translate("Validation", "The arguments end with a backslash; remove it or add the character it escapes.");
            return {};
        }

        // ThroneCore writes the config to a file and puts its path into the first argument containing %s or %config%.
        inline QString ExtraCoreConfigArg(const QString &args, const QString &config)
        {
            if (config.trimmed().isEmpty() || args.contains("%s") || args.contains("%config%")) return {};
            return QCoreApplication::translate("Validation", "Add %s to the arguments where the config file path goes; without it the config is not used.");
        }
    }

    class extracore : public outbound {
    public:
        bool HasServerEndpoint() override { return false; }

        QString socksAddress = "127.0.0.1";
        int socksPort = 1080;
        QString extraCorePath;
        QString extraCoreArgs;
        QString extraCoreConf;
        QString extraCorePreset;
        QString goflywayKey;
        QString goflywayMode = QStringLiteral("http");
        QString yamabikoShareLink;
        bool noLogs = false;

        bool ParseFromJson(const QJsonObject &object) override;

        QJsonObject ExportToJson() override;

        QString DisplayAddress() override;

        QString DisplayType() override;

        // The config is owned by an external core, so we cannot inspect it.
        SecurityInfo GetSecurity() override { return {}; }

        QJsonObject ExportIdentity() override;

        bool IsExtraCore() override { return true; }

        [[nodiscard]] QString ResolvedExtraCorePath() const;

        [[nodiscard]] QString MissingCorePathError() const;

        [[nodiscard]] QString BuildGoflywayArgs() const;

        [[nodiscard]] QString ExpandPlaceholders(QString text) const;

        bool TryParseJuicityLink(const QString &link);

        bool TryParseGoflywayLink(const QString &link);

        bool TryParseSsrLink(const QString &link);

        bool TryParseTsubasaLink(const QString &link);

        void SyncYamabikoFromConfig();

        [[nodiscard]] static QString DefaultYamabikoConfig();

        QString ExportToLink() override;

        void Validate(Validation::Issues &issues) override;

        BuildResult Build() override
        {
            QJsonObject socksOutbound;
            socksOutbound["type"] = "socks";
            socksOutbound["server"] = socksAddress;
            socksOutbound["server_port"] = socksPort;
            return {socksOutbound, ""};
        }
    };
}
