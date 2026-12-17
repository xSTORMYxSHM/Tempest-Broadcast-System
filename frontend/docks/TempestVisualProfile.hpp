#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QString>
#include <QVector>

namespace TempestVisualProfiles {

struct Profile {
	QString id = QStringLiteral("tempest");
	QString name = QStringLiteral("TEMPEST BROADCAST");
	QString category = QStringLiteral("CORE");
	QString motif = QStringLiteral("signal");
	QString accent = QStringLiteral("#45D9FF");
	QString secondary = QStringLiteral("#8A43FF");
	QString highlight = QStringLiteral("#BDF6FF");
	QString background = QStringLiteral("#03090F");
	QString panel = QStringLiteral("#05101A");
	QString muted = QStringLiteral("#748FA4");
	QString header = QStringLiteral("TEMPEST BROADCAST // STREAM OVERLAY");
	QString footerLeft = QStringLiteral("LIVE PRODUCTION");
	QString footerCenter = QStringLiteral("STREAM READY");
	QString footerRight = QStringLiteral("TEMPEST BROADCAST");
	QString chatFooter = QStringLiteral("RELAY ONLINE // TEMPEST CHANNEL");
	QString eventLabel = QStringLiteral("STREAM EVENT");
	double hueBase = 190.0;
	double hueSpan = 105.0;
	double glowGain = 1.0;
	double motionGain = 1.0;
};

inline bool ValidColor(const QString &value)
{
	return QRegularExpression(QStringLiteral("^#[0-9A-Fa-f]{6}$")).match(value).hasMatch();
}

inline QString SafeId(QString value)
{
	value = value.trimmed().toLower();
	value.replace(QRegularExpression(QStringLiteral("[^a-z0-9_-]+")), QStringLiteral("-"));
	value.remove(QRegularExpression(QStringLiteral("^-+|-+$")));
	return value.isEmpty() ? QStringLiteral("custom") : value;
}

inline Profile Tempest()
{
	return {};
}

inline Profile Halloween()
{
	Profile value;
	value.id = QStringLiteral("halloween");
	value.name = QStringLiteral("HALLOWEEN // HAUNTED SIGNAL");
	value.category = QStringLiteral("SEASONAL // AUTUMN");
	value.motif = QStringLiteral("haunted");
	value.accent = QStringLiteral("#FF7A18");
	value.secondary = QStringLiteral("#7B2CFF");
	value.highlight = QStringLiteral("#B7FF4A");
	value.background = QStringLiteral("#08030C");
	value.panel = QStringLiteral("#0E0514");
	value.muted = QStringLiteral("#B99AC7");
	value.header = QStringLiteral("TEMPEST AFTER DARK // HAUNTED SIGNAL");
	value.footerLeft = QStringLiteral("MIDNIGHT PRODUCTION");
	value.footerCenter = QStringLiteral("THE VEIL IS OPEN");
	value.footerRight = QStringLiteral("TEMPEST AFTER DARK");
	value.chatFooter = QStringLiteral("SOUL SIGNAL LOCKED // TWITCH");
	value.eventLabel = QStringLiteral("SUPERNATURAL EVENT");
	value.hueBase = 24.0;
	value.hueSpan = 68.0;
	value.glowGain = 1.18;
	value.motionGain = 1.05;
	return value;
}

inline Profile Winter()
{
	Profile value;
	value.id = QStringLiteral("winter");
	value.name = QStringLiteral("WINTER // FROZEN RELAY");
	value.category = QStringLiteral("SEASONAL // WINTER");
	value.motif = QStringLiteral("frost");
	value.accent = QStringLiteral("#7DEBFF");
	value.secondary = QStringLiteral("#6B7CFF");
	value.highlight = QStringLiteral("#F4FDFF");
	value.background = QStringLiteral("#020812");
	value.panel = QStringLiteral("#071527");
	value.muted = QStringLiteral("#93ACC5");
	value.header = QStringLiteral("TEMPEST WINTER RELAY // FROZEN SIGNAL");
	value.footerLeft = QStringLiteral("WINTER PRODUCTION");
	value.footerCenter = QStringLiteral("RELAY THAWED");
	value.footerRight = QStringLiteral("FROZEN MAINFRAME");
	value.chatFooter = QStringLiteral("FROZEN CHAT RELAY // ONLINE");
	value.eventLabel = QStringLiteral("WINTER SIGNAL EVENT");
	value.hueBase = 188.0;
	value.hueSpan = 44.0;
	value.glowGain = 1.12;
	value.motionGain = 0.82;
	return value;
}

inline Profile Spring()
{
	Profile value;
	value.id = QStringLiteral("spring");
	value.name = QStringLiteral("SPRING // BLOOM CIRCUIT");
	value.category = QStringLiteral("SEASONAL // SPRING");
	value.motif = QStringLiteral("bloom");
	value.accent = QStringLiteral("#55F0A6");
	value.secondary = QStringLiteral("#FF67B3");
	value.highlight = QStringLiteral("#F3FFD2");
	value.background = QStringLiteral("#03100C");
	value.panel = QStringLiteral("#082019");
	value.muted = QStringLiteral("#8FBBA9");
	value.header = QStringLiteral("TEMPEST BLOOM CIRCUIT // SIGNAL IN FLOWER");
	value.footerLeft = QStringLiteral("SPRING PRODUCTION");
	value.footerCenter = QStringLiteral("BLOOM LINK READY");
	value.footerRight = QStringLiteral("VERDANT MAINFRAME");
	value.chatFooter = QStringLiteral("GARDEN CHAT RELAY // ONLINE");
	value.eventLabel = QStringLiteral("BLOOM SIGNAL EVENT");
	value.hueBase = 142.0;
	value.hueSpan = 190.0;
	value.glowGain = 0.96;
	value.motionGain = 0.9;
	return value;
}

inline Profile Summer()
{
	Profile value;
	value.id = QStringLiteral("summer");
	value.name = QStringLiteral("SUMMER // SOLAR FLARE");
	value.category = QStringLiteral("SEASONAL // SUMMER");
	value.motif = QStringLiteral("solar");
	value.accent = QStringLiteral("#FFB21C");
	value.secondary = QStringLiteral("#FF3D67");
	value.highlight = QStringLiteral("#FFF3A6");
	value.background = QStringLiteral("#120703");
	value.panel = QStringLiteral("#241006");
	value.muted = QStringLiteral("#C69B7A");
	value.header = QStringLiteral("TEMPEST SOLAR ARRAY // HIGH ENERGY SIGNAL");
	value.footerLeft = QStringLiteral("SUMMER PRODUCTION");
	value.footerCenter = QStringLiteral("SOLAR LINK READY");
	value.footerRight = QStringLiteral("DAYSTAR MAINFRAME");
	value.chatFooter = QStringLiteral("SOLAR CHAT RELAY // ONLINE");
	value.eventLabel = QStringLiteral("SOLAR FLARE EVENT");
	value.hueBase = 38.0;
	value.hueSpan = 328.0;
	value.glowGain = 1.08;
	value.motionGain = 1.15;
	return value;
}

inline QVector<Profile> BuiltIns()
{
	return {Tempest(), Halloween(), Winter(), Spring(), Summer()};
}

inline QJsonObject ToJson(const Profile &profile)
{
	QJsonObject palette{{QStringLiteral("accent"), profile.accent},
			    {QStringLiteral("secondary"), profile.secondary},
			    {QStringLiteral("highlight"), profile.highlight},
			    {QStringLiteral("background"), profile.background},
			    {QStringLiteral("panel"), profile.panel},
			    {QStringLiteral("muted"), profile.muted}};
	QJsonObject labels{{QStringLiteral("header"), profile.header},
			   {QStringLiteral("footerLeft"), profile.footerLeft},
			   {QStringLiteral("footerCenter"), profile.footerCenter},
			   {QStringLiteral("footerRight"), profile.footerRight},
			   {QStringLiteral("chatFooter"), profile.chatFooter},
			   {QStringLiteral("event"), profile.eventLabel}};
	QJsonObject response{{QStringLiteral("hueBase"), profile.hueBase},
			     {QStringLiteral("hueSpan"), profile.hueSpan},
			     {QStringLiteral("glowGain"), profile.glowGain},
			     {QStringLiteral("motionGain"), profile.motionGain}};
	return {{QStringLiteral("schemaVersion"), 1},
		{QStringLiteral("id"), profile.id},
		{QStringLiteral("name"), profile.name},
		{QStringLiteral("category"), profile.category},
		{QStringLiteral("motif"), profile.motif},
		{QStringLiteral("palette"), palette},
		{QStringLiteral("labels"), labels},
		{QStringLiteral("response"), response}};
}

inline Profile FromJson(const QJsonObject &object, Profile fallback = Tempest())
{
	auto stringValue = [](const QJsonObject &source, const QString &key, const QString &fallbackValue) {
		const QString value = source.value(key).toString().trimmed();
		return value.isEmpty() ? fallbackValue : value;
	};
	fallback.id = SafeId(stringValue(object, QStringLiteral("id"), fallback.id));
	fallback.name = stringValue(object, QStringLiteral("name"), fallback.name);
	fallback.category = stringValue(object, QStringLiteral("category"), fallback.category);
	fallback.motif = SafeId(stringValue(object, QStringLiteral("motif"), fallback.motif));
	const QJsonObject palette = object.value(QStringLiteral("palette")).toObject();
	auto colorValue = [&palette](const QString &key, const QString &fallbackValue) {
		const QString value = palette.value(key).toString();
		return ValidColor(value) ? value.toUpper() : fallbackValue;
	};
	fallback.accent = colorValue(QStringLiteral("accent"), fallback.accent);
	fallback.secondary = colorValue(QStringLiteral("secondary"), fallback.secondary);
	fallback.highlight = colorValue(QStringLiteral("highlight"), fallback.highlight);
	fallback.background = colorValue(QStringLiteral("background"), fallback.background);
	fallback.panel = colorValue(QStringLiteral("panel"), fallback.panel);
	fallback.muted = colorValue(QStringLiteral("muted"), fallback.muted);
	const QJsonObject labels = object.value(QStringLiteral("labels")).toObject();
	fallback.header = stringValue(labels, QStringLiteral("header"), fallback.header);
	fallback.footerLeft = stringValue(labels, QStringLiteral("footerLeft"), fallback.footerLeft);
	fallback.footerCenter = stringValue(labels, QStringLiteral("footerCenter"), fallback.footerCenter);
	fallback.footerRight = stringValue(labels, QStringLiteral("footerRight"), fallback.footerRight);
	fallback.chatFooter = stringValue(labels, QStringLiteral("chatFooter"), fallback.chatFooter);
	fallback.eventLabel = stringValue(labels, QStringLiteral("event"), fallback.eventLabel);
	const QJsonObject response = object.value(QStringLiteral("response")).toObject();
	fallback.hueBase = response.value(QStringLiteral("hueBase")).toDouble(fallback.hueBase);
	fallback.hueSpan = response.value(QStringLiteral("hueSpan")).toDouble(fallback.hueSpan);
	fallback.glowGain = response.value(QStringLiteral("glowGain")).toDouble(fallback.glowGain);
	fallback.motionGain = response.value(QStringLiteral("motionGain")).toDouble(fallback.motionGain);
	return fallback;
}

inline QString Directory(const QString &root)
{
	return QDir(root).filePath(QStringLiteral("visual-profiles"));
}

inline void EnsureSeasonalFiles(const QString &root)
{
	if (root.isEmpty())
		return;
	const QString directory = Directory(root);
	if (!QDir().mkpath(directory))
		return;
	const QVector<Profile> profiles{Halloween(), Winter(), Spring(), Summer()};
	for (const Profile &profile : profiles) {
		const QString path = QDir(directory).filePath(profile.id + QStringLiteral(".json"));
		if (QFileInfo::exists(path))
			continue;
		QSaveFile file(path);
		if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
			continue;
		const QByteArray data = QJsonDocument(ToJson(profile)).toJson(QJsonDocument::Indented);
		if (file.write(data) == data.size())
			file.commit();
	}
}

inline QVector<Profile> Load(const QString &root)
{
	QVector<Profile> profiles = BuiltIns();
	if (root.isEmpty())
		return profiles;
	EnsureSeasonalFiles(root);
	const QDir directory(Directory(root));
	for (const QString &filename : directory.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name)) {
		QFile file(directory.filePath(filename));
		if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
			continue;
		const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
		if (!document.isObject())
			continue;
		const QString requestedId = SafeId(document.object().value(QStringLiteral("id")).toString());
		int existing = -1;
		for (int i = 0; i < profiles.size(); ++i) {
			if (profiles[i].id == requestedId) {
				existing = i;
				break;
			}
		}
		const Profile fallback = existing >= 0 ? profiles[existing] : Tempest();
		Profile profile = FromJson(document.object(), fallback);
		if (existing >= 0)
			profiles[existing] = profile;
		else
			profiles.push_back(profile);
	}
	return profiles;
}

inline Profile Find(const QVector<Profile> &profiles, const QString &id)
{
	for (const Profile &profile : profiles) {
		if (profile.id == id)
			return profile;
	}
	return Tempest();
}

} // namespace TempestVisualProfiles
