#include "TempestAssetVault.hpp"

#include "TempestMediaBay.hpp"
#include "TempestSequenceDirector.hpp"

#include <OBSApp.hpp>
#include <widgets/OBSBasic.hpp>

#include <obs.hpp>

#include <QCheckBox>
#include <QColor>
#include <QColorDialog>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QFont>
#include <QFontComboBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <cstring>

#include "moc_TempestAssetVault.cpp"

namespace {
constexpr char ConfigSection[] = "TempestAssetVault";
constexpr char AssetBusName[] = "Tempest // Asset Bus";

enum class AssetKind {
	Image,
	Media,
	Browser,
	Text,
};

const QStringList ImageExtensions = {
	QStringLiteral("bmp"), QStringLiteral("gif"), QStringLiteral("jpeg"), QStringLiteral("jpg"),
#ifdef _WIN32
	QStringLiteral("jxr"),
#endif
	QStringLiteral("png"), QStringLiteral("tga"), QStringLiteral("webp"),
};

const QStringList AudioExtensions = {
	QStringLiteral("3ga"),  QStringLiteral("669"),  QStringLiteral("a52"),  QStringLiteral("aac"),
	QStringLiteral("ac3"),  QStringLiteral("adt"),  QStringLiteral("adts"), QStringLiteral("aif"),
	QStringLiteral("aifc"), QStringLiteral("aiff"), QStringLiteral("amb"),  QStringLiteral("amr"),
	QStringLiteral("aob"),  QStringLiteral("ape"),  QStringLiteral("au"),   QStringLiteral("awb"),
	QStringLiteral("caf"),  QStringLiteral("dts"),  QStringLiteral("flac"), QStringLiteral("it"),
	QStringLiteral("kar"),  QStringLiteral("m4a"),  QStringLiteral("m4b"),  QStringLiteral("m4p"),
	QStringLiteral("m5p"),  QStringLiteral("mid"),  QStringLiteral("mka"),  QStringLiteral("mlp"),
	QStringLiteral("mod"),  QStringLiteral("mpa"),  QStringLiteral("mp1"),  QStringLiteral("mp2"),
	QStringLiteral("mp3"),  QStringLiteral("mpc"),  QStringLiteral("mpga"), QStringLiteral("mus"),
	QStringLiteral("oga"),  QStringLiteral("ogg"),  QStringLiteral("oma"),  QStringLiteral("opus"),
	QStringLiteral("qcp"),  QStringLiteral("ra"),   QStringLiteral("rmi"),  QStringLiteral("s3m"),
	QStringLiteral("sid"),  QStringLiteral("spx"),  QStringLiteral("tak"),  QStringLiteral("thd"),
	QStringLiteral("tta"),  QStringLiteral("voc"),  QStringLiteral("vqf"),  QStringLiteral("w64"),
	QStringLiteral("wav"),  QStringLiteral("wma"),  QStringLiteral("wv"),   QStringLiteral("xa"),
	QStringLiteral("xm"),
};

const QStringList VideoExtensions = {
	QStringLiteral("3g2"),   QStringLiteral("3gp"),  QStringLiteral("3gp2"),  QStringLiteral("3gpp"),
	QStringLiteral("amv"),   QStringLiteral("asf"),  QStringLiteral("avi"),   QStringLiteral("bik"),
	QStringLiteral("crf"),   QStringLiteral("divx"), QStringLiteral("drc"),   QStringLiteral("dv"),
	QStringLiteral("evo"),   QStringLiteral("f4v"),  QStringLiteral("flv"),   QStringLiteral("gvi"),
	QStringLiteral("gxf"),   QStringLiteral("iso"),  QStringLiteral("m1v"),   QStringLiteral("m2v"),
	QStringLiteral("m2t"),   QStringLiteral("m2ts"), QStringLiteral("m4v"),   QStringLiteral("mkv"),
	QStringLiteral("mov"),   QStringLiteral("mp2v"), QStringLiteral("mp4"),   QStringLiteral("mp4v"),
	QStringLiteral("mpe"),   QStringLiteral("mpeg"), QStringLiteral("mpeg1"), QStringLiteral("mpeg2"),
	QStringLiteral("mpeg4"), QStringLiteral("mpg"),  QStringLiteral("mpv2"),  QStringLiteral("mts"),
	QStringLiteral("mtv"),   QStringLiteral("mxf"),  QStringLiteral("mxg"),   QStringLiteral("nsv"),
	QStringLiteral("nuv"),   QStringLiteral("ogm"),  QStringLiteral("ogv"),   QStringLiteral("ogx"),
	QStringLiteral("ps"),    QStringLiteral("rec"),  QStringLiteral("rm"),    QStringLiteral("rmvb"),
	QStringLiteral("rpl"),   QStringLiteral("thp"),  QStringLiteral("tod"),   QStringLiteral("ts"),
	QStringLiteral("tts"),   QStringLiteral("txd"),  QStringLiteral("vob"),   QStringLiteral("vro"),
	QStringLiteral("webm"),  QStringLiteral("wm"),   QStringLiteral("wmv"),   QStringLiteral("wtv"),
};

const QStringList BrowserExtensions = {
	QStringLiteral("htm"),
	QStringLiteral("html"),
	QStringLiteral("svg"),
};

const QStringList TextExtensions = {
	QStringLiteral("json"),
	QStringLiteral("log"),
	QStringLiteral("txt"),
};

bool HasExtension(const QStringList &extensions, const QString &suffix)
{
	return extensions.contains(suffix, Qt::CaseInsensitive);
}

AssetKind KindForFile(const QFileInfo &info)
{
	const QString suffix = info.suffix();
	if (HasExtension(ImageExtensions, suffix)) {
		return AssetKind::Image;
	}
	if (HasExtension(AudioExtensions, suffix) || HasExtension(VideoExtensions, suffix)) {
		return AssetKind::Media;
	}
	if (HasExtension(BrowserExtensions, suffix)) {
		return AssetKind::Browser;
	}
	return AssetKind::Text;
}

QString KindName(AssetKind kind, const QFileInfo &info)
{
	switch (kind) {
	case AssetKind::Image:
		return info.suffix().compare(QStringLiteral("gif"), Qt::CaseInsensitive) == 0
			       ? QStringLiteral("ANIMATED IMAGE")
			       : QStringLiteral("IMAGE");
	case AssetKind::Media:
		return HasExtension(AudioExtensions, info.suffix()) ? QStringLiteral("AUDIO") : QStringLiteral("VIDEO");
	case AssetKind::Browser:
		return info.suffix().compare(QStringLiteral("svg"), Qt::CaseInsensitive) == 0
			       ? QStringLiteral("VECTOR IMAGE")
			       : QStringLiteral("BROWSER");
	case AssetKind::Text:
		return QStringLiteral("TEXT / DATA");
	}
	return QStringLiteral("ASSET");
}

QStringList SupportedAssetFilters()
{
	QStringList filters;
	for (const QStringList *extensions :
	     {&ImageExtensions, &AudioExtensions, &VideoExtensions, &BrowserExtensions, &TextExtensions}) {
		for (const QString &extension : *extensions) {
			filters.push_back(QStringLiteral("*.%1").arg(extension));
		}
	}
	filters.removeDuplicates();
	return filters;
}

const QStringList BankNames = {
	QStringLiteral("UNASSIGNED"), QStringLiteral("AUDIO REACTIVE"), QStringLiteral("FRACTAL"),
	QStringLiteral("STATIC / NON-AUDIO"), QStringLiteral("AVATAR"), QStringLiteral("TEXT"),
	QStringLiteral("ALERT"), QStringLiteral("OVERLAY"),
};

const QString AudioReactiveBehavior = QStringLiteral("AUDIO REACTIVE");
const QString StaticBehavior = QStringLiteral("STATIC / NON-AUDIO");
const QString OtherBehavior = QStringLiteral("OTHER ASSETS");

QByteArray HtmlPreview(const QString &path)
{
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly)) {
		return {};
	}
	return file.read(256 * 1024);
}

bool IsStaticHtml(const QFileInfo &info, const QByteArray &html)
{
	return info.suffix().compare(QStringLiteral("html"), Qt::CaseInsensitive) == 0 &&
	       (html.contains("name=\"tempest-reactivity\" content=\"static\"") ||
		html.contains("name='tempest-reactivity' content='static'"));
}

bool IsAudioReactiveHtml(const QFileInfo &info, const QByteArray &html)
{
	if (info.suffix().compare(QStringLiteral("html"), Qt::CaseInsensitive) != 0) {
		return false;
	}
	if (IsStaticHtml(info, html)) {
		return false;
	}
	if (html.contains("name=\"tempest-reactivity\" content=\"audio\"") ||
	    html.contains("name='tempest-reactivity' content='audio'")) {
		return true;
	}
	if (info.fileName().startsWith(QStringLiteral("hud-"), Qt::CaseInsensitive) ||
	    info.dir().dirName().compare(QStringLiteral("vault-elements"), Qt::CaseInsensitive) == 0) {
		return true;
	}
	return html.contains("tempestTelemetry") || html.contains("telemetry.json");
}

QString TitleCaseAssetWords(QString value)
{
	value.replace(QRegularExpression(QStringLiteral("[-_]+")), QStringLiteral(" "));
	QStringList words = value.split(QLatin1Char(' '), Qt::SkipEmptyParts);
	for (QString &word : words) {
		const QString lower = word.toLower();
		if (lower == QStringLiteral("hud") || lower == QStringLiteral("brb") ||
		    lower == QStringLiteral("obs") || lower == QStringLiteral("dj")) {
			word = lower.toUpper();
		} else if (!word.isEmpty()) {
			word = word.left(1).toUpper() + word.mid(1).toLower();
		}
	}
	return words.join(QLatin1Char(' '));
}

QString HtmlMetaContent(const QByteArray &html, const QString &name)
{
	const QRegularExpression expression(
		QStringLiteral("<meta\\s+name=[\\\"']%1[\\\"']\\s+content=[\\\"']([^\\\"']*)[\\\"']")
			.arg(QRegularExpression::escape(name)),
		QRegularExpression::CaseInsensitiveOption);
	return expression.match(QString::fromUtf8(html)).captured(1).trimmed();
}

QString GeneratedAssetName(const QFileInfo &info, const QByteArray &html, QString baseName)
{
	const QString orientation = HtmlMetaContent(html, QStringLiteral("tempest-orientation"));
	const bool portrait = orientation.compare(QStringLiteral("portrait"), Qt::CaseInsensitive) == 0 ||
			      baseName.startsWith(QStringLiteral("portrait-"), Qt::CaseInsensitive) ||
			      baseName.contains(QStringLiteral("-portrait-"), Qt::CaseInsensitive);
	const QString orientationLabel = portrait ? QStringLiteral("Portrait") : QStringLiteral("Landscape");
	const QString themeId = HtmlMetaContent(html, QStringLiteral("tempest-theme"));
	const QString themeLabel = themeId.isEmpty() || themeId.compare(QStringLiteral("tempest"), Qt::CaseInsensitive) == 0
					   ? QString()
					   : TitleCaseAssetWords(themeId);
	auto qualified = [&orientationLabel, &themeLabel](const QString &label) {
		return themeLabel.isEmpty() ? QStringLiteral("%1 — %2").arg(label, orientationLabel)
					    : QStringLiteral("%1 — %2 — %3").arg(label, themeLabel, orientationLabel);
	};

	const QRegularExpression componentExpression(
		QStringLiteral("^[a-z0-9-]+--\\d+-(.+)$"), QRegularExpression::CaseInsensitiveOption);
	const QRegularExpressionMatch componentMatch = componentExpression.match(baseName);
	if (componentMatch.hasMatch()) {
		QString component = componentMatch.captured(1).toLower();
		if (component.startsWith(QStringLiteral("portrait-")))
			component.remove(0, QStringLiteral("portrait-").size());
		if (component == QStringLiteral("scanlines"))
			return qualified(QStringLiteral("Scanline Background"));
		if (component == QStringLiteral("signal-frame"))
			return qualified(QStringLiteral("Stream Frame"));
		if (component == QStringLiteral("reactor-core"))
			return qualified(QStringLiteral("Reactor Core"));
		if (component == QStringLiteral("uplink-header"))
			return qualified(QStringLiteral("Status Header"));
		if (component == QStringLiteral("title-plate"))
			return qualified(QStringLiteral("Title Panel"));
		if (component == QStringLiteral("countdown"))
			return qualified(QStringLiteral("Countdown Timer"));
		if (component == QStringLiteral("rotation-message"))
			return qualified(QStringLiteral("Rotating Message"));
		if (component == QStringLiteral("spectrum"))
			return qualified(QStringLiteral("Audio Spectrum"));
		if (component == QStringLiteral("footer-plate"))
			return qualified(QStringLiteral("Footer Panel"));
		if (component == QStringLiteral("orbit-badge"))
			return qualified(QStringLiteral("Orbit Badge"));
		if (component == QStringLiteral("telemetry-plate"))
			return qualified(QStringLiteral("Telemetry Panel"));
		if (component == QStringLiteral("archive-ticker") || component == QStringLiteral("stream-ticker"))
			return qualified(QStringLiteral("Stream Ticker"));
		if (component == QStringLiteral("alert-popup"))
			return qualified(QStringLiteral("Alert Popup"));
		if (component == QStringLiteral("signal-rail"))
			return qualified(QStringLiteral("Signal Meter"));
		if (component == QStringLiteral("operator-lower-third") ||
		    component == QStringLiteral("creator-lower-third"))
			return qualified(QStringLiteral("Creator Lower Third"));
		if (component == QStringLiteral("radio-player-template") ||
		    component == QStringLiteral("radio-player") ||
		    component == QStringLiteral("storm-horizon-player"))
			return qualified(QStringLiteral("Radio Player"));
	}

	if (html.contains("id=\"tempest-state\"") || html.contains("id='tempest-state'")) {
		QString modeName = baseName.toLower();
		if (!themeId.isEmpty())
			modeName.remove(QRegularExpression(QStringLiteral("^%1-").arg(QRegularExpression::escape(themeId)),
							 QRegularExpression::CaseInsensitiveOption));
		if (modeName.startsWith(QStringLiteral("portrait-")))
			modeName.remove(0, QStringLiteral("portrait-").size());
		if (modeName == QStringLiteral("starting-soon"))
			return qualified(QStringLiteral("Starting Soon"));
		if (modeName == QStringLiteral("brb"))
			return qualified(QStringLiteral("Be Right Back"));
		if (modeName == QStringLiteral("stream-ending"))
			return qualified(QStringLiteral("Stream Ending"));
		if (modeName == QStringLiteral("live-hud"))
			return qualified(QStringLiteral("Live Overlay"));
		if (modeName == QStringLiteral("starting-screen"))
			return qualified(QStringLiteral("Starting Screen"));
	}

	Q_UNUSED(info);
	return {};
}

QString FriendlyAssetName(const QFileInfo &info, const QByteArray &html)
{
	QString baseName = info.completeBaseName();
	const bool staticSuffix = baseName.endsWith(QStringLiteral("-static"), Qt::CaseInsensitive);
	if (staticSuffix)
		baseName.chop(QStringLiteral("-static").size());
	const bool hudAsset = baseName.startsWith(QStringLiteral("hud-"), Qt::CaseInsensitive);
	const QString hudId = hudAsset ? baseName.mid(4) : QString();
	if (hudId.compare(QStringLiteral("chat-terminal"), Qt::CaseInsensitive) == 0)
		return QStringLiteral("Chat HUD");
	if (hudId.compare(QStringLiteral("now-playing"), Qt::CaseInsensitive) == 0)
		return QStringLiteral("Now Playing HUD");
	if (hudId.compare(QStringLiteral("signal-frame"), Qt::CaseInsensitive) == 0)
		return QStringLiteral("Stream Frame");
	if (hudId.compare(QStringLiteral("transmission-plate"), Qt::CaseInsensitive) == 0)
		return QStringLiteral("Info Plate");
	if (hudId.compare(QStringLiteral("storm-horizon-radio"), Qt::CaseInsensitive) == 0)
		return QStringLiteral("Radio Player");

	const bool anonymousHud = hudAsset &&
				  QRegularExpression(QStringLiteral("^[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}$"),
						     QRegularExpression::CaseInsensitiveOption)
					  .match(hudId)
					  .hasMatch();
	if (anonymousHud) {
		const QRegularExpression stateExpression(
			QStringLiteral("<script\\s+id=[\\\"']hud-state[\\\"'][^>]*>(\\{.*?\\})</script>"),
			QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
		const QRegularExpressionMatch match = stateExpression.match(QString::fromUtf8(html));
		if (match.hasMatch()) {
			const QJsonDocument state = QJsonDocument::fromJson(match.captured(1).toUtf8());
			const QString assetName = state.object().value(QStringLiteral("assetName")).toString().trimmed();
			if (!assetName.isEmpty())
				return assetName;
			const QString primary = state.object().value(QStringLiteral("primary")).toString().trimmed();
			if (!primary.isEmpty())
				return QStringLiteral("%1 — Custom HUD").arg(TitleCaseAssetWords(primary));
		}
	}

	const QString generatedName = GeneratedAssetName(info, html, baseName);
	if (!generatedName.isEmpty())
		return generatedName;

	QString name = baseName;
	name.remove(
		QRegularExpression(QStringLiteral("^[a-z0-9-]+--\\d+-"), QRegularExpression::CaseInsensitiveOption));
	if (hudAsset) {
		name.remove(0, 4);
	}
	QString friendlyName = TitleCaseAssetWords(name);
	if (friendlyName.isEmpty())
		friendlyName = info.fileName();
	if (hudAsset && !anonymousHud) {
		friendlyName += QStringLiteral(" HUD");
	}
	return friendlyName;
}
} // namespace

TempestAssetVault::TempestAssetVault(OBSBasic *main, TempestSequenceDirector *director, TempestMediaBay *mediaBay,
				     QWidget *parent)
	: OBSDock(parent),
	  main(main),
	  director(director),
	  mediaBay(mediaBay)
{
	setObjectName(QStringLiteral("tempestAssetVault"));
	setWindowTitle(QStringLiteral("Asset Library"));
	setMinimumWidth(380);
	BuildInterface();
	EnableContentScaling(objectName());
	LoadState();
	RebuildRootSelector();

	scanTimer.setInterval(0);
	connect(&scanTimer, &QTimer::timeout, this, &TempestAssetVault::ScanBatch);
	directoryWatcher = new QFileSystemWatcher(this);
	watcherDebounce.setSingleShot(true);
	watcherDebounce.setInterval(650);
	connect(directoryWatcher, &QFileSystemWatcher::directoryChanged, this, &TempestAssetVault::ScheduleRescan);
	connect(directoryWatcher, &QFileSystemWatcher::fileChanged, this, &TempestAssetVault::ScheduleRescan);
	connect(&watcherDebounce, &QTimer::timeout, this, &TempestAssetVault::StartScan);
	if (roots.isEmpty()) {
		SetStatus(QStringLiteral("ADD AN ASSET FOLDER TO BEGIN INDEXING"));
	} else {
		StartScan();
	}
}

TempestAssetVault::~TempestAssetVault() = default;

void TempestAssetVault::BuildInterface()
{
	auto *root = new QWidget(this);
	root->setObjectName(QStringLiteral("tempestAssetRoot"));
	root->setStyleSheet(QStringLiteral(R"(
		QWidget#tempestAssetRoot { background: #07131e; }
		QLabel#vaultTitle { color: #45d9ff; font-size: 15px; font-weight: 700; letter-spacing: 2px; }
		QLabel#vaultSubtitle { color: #748fa4; font-size: 10px; letter-spacing: 1px; }
		QLabel#vaultDetails { color: #9eb7c8; padding: 7px; border: 1px solid #1f506d; background: #06101a; }
		QLabel#vaultStatus { color: #45d9ff; font-size: 10px; }
		QComboBox, QLineEdit, QListWidget { background: #06101a; border: 1px solid #1f506d; color: #bdf6ff; }
		QComboBox, QLineEdit { min-height: 29px; padding: 0 7px; }
		QListWidget::item { min-height: 27px; border-bottom: 1px solid #102c3e; padding: 3px 6px; }
		QListWidget::item:selected { background: #073c5f; border: 1px solid #45d9ff; }
		QPushButton { min-height: 31px; border: 1px solid #1f506d; background: #0d2230; color: #bdf6ff; font-weight: 700; padding: 0 8px; }
		QPushButton:hover { border-color: #45d9ff; background: #0c456b; }
		QPushButton:disabled { color: #40576a; border-color: #172d3d; background: #091721; }
		QCheckBox { color: #9eb7c8; }
	)"));
	auto *layout = new QVBoxLayout(root);
	layout->setContentsMargins(10, 10, 10, 10);
	layout->setSpacing(7);
	auto *title = new QLabel(QStringLiteral("ASSET LIBRARY"), root);
	title->setObjectName(QStringLiteral("vaultTitle"));
	auto *subtitle = new QLabel(QStringLiteral("Indexed media, overlays, and reusable stream assets"), root);
	subtitle->setObjectName(QStringLiteral("vaultSubtitle"));
	layout->addWidget(title);
	layout->addWidget(subtitle);

	auto *rootRow = new QHBoxLayout();
	rootsSelector = new QComboBox(root);
	rootsSelector->setObjectName(QStringLiteral("tempestVaultRoots"));
	rootsSelector->setAccessibleName(QStringLiteral("Asset folder view"));
	auto *addRoot = new QPushButton(QStringLiteral("ADD FOLDER"), root);
	auto *removeRoot = new QPushButton(QStringLiteral("REMOVE"), root);
	connect(addRoot, &QPushButton::clicked, this, &TempestAssetVault::AddRootFolder);
	connect(removeRoot, &QPushButton::clicked, this, &TempestAssetVault::RemoveRootFolder);
	connect(rootsSelector, &QComboBox::currentIndexChanged, this, &TempestAssetVault::RebuildAssetList);
	rootRow->addWidget(rootsSelector, 1);
	rootRow->addWidget(addRoot);
	rootRow->addWidget(removeRoot);
	layout->addLayout(rootRow);

	searchField = new QLineEdit(root);
	searchField->setObjectName(QStringLiteral("tempestVaultSearch"));
	searchField->setPlaceholderText(QStringLiteral("Search this folder view..."));
	layout->addWidget(searchField);

	auto *filterRow = new QHBoxLayout();
	behaviorFilter = new QComboBox(root);
	behaviorFilter->setAccessibleName(QStringLiteral("Audio behavior filter"));
	behaviorFilter->addItem(QStringLiteral("ALL VERSIONS"), QString());
	behaviorFilter->addItem(QStringLiteral("AUDIO REACTIVE"), AudioReactiveBehavior);
	behaviorFilter->addItem(QStringLiteral("STATIC / NON-AUDIO"), StaticBehavior);
	behaviorFilter->addItem(QStringLiteral("OTHER ASSETS"), OtherBehavior);
	bankFilter = new QComboBox(root);
	bankFilter->setAccessibleName(QStringLiteral("Optional asset tag filter"));
	bankFilter->addItem(QStringLiteral("ALL TAGS"), QString());
	for (const QString &bank : BankNames) {
		bankFilter->addItem(bank == QStringLiteral("UNASSIGNED") ? QStringLiteral("NO TAG") : bank, bank);
	}
	connect(searchField, &QLineEdit::textChanged, this, &TempestAssetVault::RebuildAssetList);
	connect(behaviorFilter, &QComboBox::currentIndexChanged, this, &TempestAssetVault::RebuildAssetList);
	connect(bankFilter, &QComboBox::currentIndexChanged, this, &TempestAssetVault::RebuildAssetList);
	filterRow->addWidget(behaviorFilter, 1);
	filterRow->addWidget(bankFilter);
	layout->addLayout(filterRow);

	assetList = new QListWidget(root);
	assetList->setObjectName(QStringLiteral("tempestVaultAssetList"));
	assetList->setAccessibleName(QStringLiteral("Indexed media and overlay assets"));
	assetList->setTextElideMode(Qt::ElideRight);
	assetList->setUniformItemSizes(true);
	connect(assetList, &QListWidget::currentRowChanged, this, &TempestAssetVault::SelectAsset);
	connect(assetList, &QListWidget::itemDoubleClicked, this, &TempestAssetVault::LoadSelectedAsset);
	layout->addWidget(assetList, 1);

	detailLabel = new QLabel(QStringLiteral("NO ASSET SELECTED"), root);
	detailLabel->setObjectName(QStringLiteral("vaultDetails"));
	detailLabel->setWordWrap(true);
	layout->addWidget(detailLabel);

	auto *fontRow = new QHBoxLayout();
	auto *fontLabel = new QLabel(QStringLiteral("FONT"), root);
	fontLabel->setObjectName(QStringLiteral("vaultSubtitle"));
	assetFontSelector = new QFontComboBox(root);
	assetFontSelector->setAccessibleName(QStringLiteral("Selected overlay font"));
	assetFontSelector->setToolTip(
		QStringLiteral("Font for this browser overlay. The selection is saved per asset."));
	assetFontSelector->setCurrentFont(QFont(QStringLiteral("Segoe UI")));
	fontRow->addWidget(fontLabel);
	fontRow->addWidget(assetFontSelector, 1);
	layout->addLayout(fontRow);
	connect(assetFontSelector, &QFontComboBox::currentFontChanged, this,
		&TempestAssetVault::ChangeSelectedFont);

	auto *colorRow = new QHBoxLayout();
	auto *colorLabel = new QLabel(QStringLiteral("STATIC COLOR"), root);
	colorLabel->setObjectName(QStringLiteral("vaultSubtitle"));
	staticColorButton = new QPushButton(root);
	staticColorButton->setAccessibleName(QStringLiteral("Selected static overlay color"));
	staticColorButton->setToolTip(
		QStringLiteral("Overall accent, glow, core, and text color for this static browser overlay."));
	UpdateStaticColorButton(QStringLiteral("#45D9FF"));
	colorRow->addWidget(colorLabel);
	colorRow->addWidget(staticColorButton, 1);
	layout->addLayout(colorRow);
	connect(staticColorButton, &QPushButton::clicked, this, &TempestAssetVault::ChooseSelectedColor);

	auto *bankRow = new QHBoxLayout();
	assignBankSelector = new QComboBox(root);
	for (const QString &bank : BankNames) {
		assignBankSelector->addItem(bank == QStringLiteral("UNASSIGNED") ? QStringLiteral("NO TAG") : bank, bank);
	}
	auto *assign = new QPushButton(QStringLiteral("SET TAG"), root);
	connect(assign, &QPushButton::clicked, this, &TempestAssetVault::AssignBank);
	bankRow->addWidget(assignBankSelector, 1);
	bankRow->addWidget(assign);
	layout->addLayout(bankRow);

	loopOnBus = new QCheckBox(QStringLiteral("Loop media"), root);
	loopOnBus->setToolTip(QStringLiteral("Loop video or audio when it is added or queued."));
	layout->addWidget(loopOnBus);
	loadButton = new QPushButton(QStringLiteral("SELECT AN ASSET"), root);
	loadButton->setToolTip(QStringLiteral("Add or update the selected asset in the active scene."));
	queueButton = new QPushButton(QStringLiteral("ADD TO SEQUENCE"), root);
	queueButton->setToolTip(QStringLiteral("Add the selected media file to the current sequence."));
	auto *openFolder = new QPushButton(QStringLiteral("SHOW IN FOLDER"), root);
	connect(loadButton, &QPushButton::clicked, this, &TempestAssetVault::LoadSelectedAsset);
	connect(queueButton, &QPushButton::clicked, this, &TempestAssetVault::AddSelectedToSequence);
	connect(openFolder, &QPushButton::clicked, this, &TempestAssetVault::OpenSelectedFolder);
	layout->addWidget(loadButton);
	layout->addWidget(queueButton);
	layout->addWidget(openFolder);

	auto *refresh = new QPushButton(QStringLiteral("RESCAN"), root);
	refresh->setToolTip(QStringLiteral("Rescan all configured asset folders."));
	connect(refresh, &QPushButton::clicked, this, &TempestAssetVault::StartScan);
	layout->addWidget(refresh);
	statusLabel = new QLabel(QStringLiteral("LIBRARY INITIALIZING"), root);
	statusLabel->setObjectName(QStringLiteral("vaultStatus"));
	statusLabel->setWordWrap(true);
	layout->addWidget(statusLabel);
	setWidget(root);
	loadButton->setEnabled(false);
	queueButton->setEnabled(false);
	assetFontSelector->setEnabled(false);
	staticColorButton->setEnabled(false);
}

void TempestAssetVault::LoadState()
{
	config_t *config = App()->GetUserConfig();
	const QJsonDocument rootDocument =
		QJsonDocument::fromJson(QByteArray(config_get_string(config, ConfigSection, "Roots")));
	if (rootDocument.isArray()) {
		for (const QJsonValue &value : rootDocument.array()) {
			const QString path = NormalizePath(value.toString());
			if (!path.isEmpty() && QDir(path).exists() && !roots.contains(path, Qt::CaseInsensitive)) {
				roots.push_back(path);
			}
		}
	}
	const QJsonDocument bankDocument =
		QJsonDocument::fromJson(QByteArray(config_get_string(config, ConfigSection, "Banks")));
	if (bankDocument.isObject()) {
		const QJsonObject object = bankDocument.object();
		for (auto it = object.begin(); it != object.end(); ++it) {
			banks.insert(NormalizePath(it.key()), it.value().toString(QStringLiteral("UNASSIGNED")));
		}
	}
	const QJsonDocument fontDocument =
		QJsonDocument::fromJson(QByteArray(config_get_string(config, ConfigSection, "AssetFonts")));
	if (fontDocument.isObject()) {
		const QJsonObject object = fontDocument.object();
		for (auto it = object.begin(); it != object.end(); ++it) {
			const QString family = it.value().toString().trimmed();
			if (!family.isEmpty())
				assetFonts.insert(NormalizePath(it.key()), family);
		}
	}
	const QJsonDocument colorDocument =
		QJsonDocument::fromJson(QByteArray(config_get_string(config, ConfigSection, "StaticColors")));
	if (colorDocument.isObject()) {
		const QJsonObject object = colorDocument.object();
		for (auto it = object.begin(); it != object.end(); ++it) {
			const QString color = it.value().toString().trimmed().toUpper();
			if (QRegularExpression(QStringLiteral("^#[0-9A-F]{6}$")).match(color).hasMatch())
				assetColors.insert(NormalizePath(it.key()), color);
		}
	}
	char controlDeckPath[1024];
	if (GetAppConfigPath(controlDeckPath, sizeof(controlDeckPath), "tempest-broadcast-system/control-deck") > 0) {
		const QString path = NormalizePath(QString::fromUtf8(controlDeckPath));
		managedRoot = path;
		const QString profilesPath = NormalizePath(QDir(path).filePath(QStringLiteral("profiles")));
		const QString elementsPath = NormalizePath(QDir(path).filePath(QStringLiteral("vault-elements")));
		for (qsizetype index = roots.size() - 1; index >= 0; --index) {
			if (roots[index].compare(profilesPath, Qt::CaseInsensitive) == 0 ||
			    roots[index].compare(elementsPath, Qt::CaseInsensitive) == 0) {
				roots.removeAt(index);
			}
		}
		QDir().mkpath(path);
		if (!roots.contains(path, Qt::CaseInsensitive)) {
			roots.prepend(path);
		}
	}
}

void TempestAssetVault::SaveRoots()
{
	QJsonArray array;
	for (const QString &root : roots) {
		array.append(root);
	}
	const QByteArray json = QJsonDocument(array).toJson(QJsonDocument::Compact);
	config_t *config = App()->GetUserConfig();
	config_set_string(config, ConfigSection, "Roots", json.constData());
	config_save_safe(config, "tmp", nullptr);
}

void TempestAssetVault::SaveBanks()
{
	QJsonObject object;
	for (auto it = banks.cbegin(); it != banks.cend(); ++it) {
		object.insert(it.key(), it.value());
	}
	const QByteArray json = QJsonDocument(object).toJson(QJsonDocument::Compact);
	config_t *config = App()->GetUserConfig();
	config_set_string(config, ConfigSection, "Banks", json.constData());
	config_save_safe(config, "tmp", nullptr);
}

void TempestAssetVault::SaveFonts()
{
	QJsonObject object;
	for (auto it = assetFonts.cbegin(); it != assetFonts.cend(); ++it)
		object.insert(it.key(), it.value());
	const QByteArray json = QJsonDocument(object).toJson(QJsonDocument::Compact);
	config_t *config = App()->GetUserConfig();
	config_set_string(config, ConfigSection, "AssetFonts", json.constData());
	config_save_safe(config, "tmp", nullptr);
}

void TempestAssetVault::SaveColors()
{
	QJsonObject object;
	for (auto it = assetColors.cbegin(); it != assetColors.cend(); ++it)
		object.insert(it.key(), it.value());
	const QByteArray json = QJsonDocument(object).toJson(QJsonDocument::Compact);
	config_t *config = App()->GetUserConfig();
	config_set_string(config, ConfigSection, "StaticColors", json.constData());
	config_save_safe(config, "tmp", nullptr);
}

void TempestAssetVault::RebuildRootSelector()
{
	const QString selected = rootsSelector->currentData().toString();
	QSignalBlocker blocker(rootsSelector);
	rootsSelector->clear();
	if (roots.isEmpty()) {
		rootsSelector->addItem(QStringLiteral("No indexed folders"), QString());
	} else {
		rootsSelector->addItem(QStringLiteral("ALL FOLDERS"), QString());
		rootsSelector->setItemData(0, QStringLiteral("Show assets from every indexed folder."), Qt::ToolTipRole);
		for (const QString &root : roots) {
			const QFileInfo info(root);
			QString label = root.compare(managedRoot, Qt::CaseInsensitive) == 0
						? QStringLiteral("BUILT-IN ASSETS")
						: info.fileName();
			if (label.isEmpty()) {
				label = QDir::toNativeSeparators(root);
			}
			rootsSelector->addItem(label, root);
			rootsSelector->setItemData(rootsSelector->count() - 1, QDir::toNativeSeparators(root),
						   Qt::ToolTipRole);
		}
	}
	const int index = rootsSelector->findData(selected);
	if (index >= 0) {
		rootsSelector->setCurrentIndex(index);
	}
}

void TempestAssetVault::AddRootFolder()
{
	const QString initial = QDir(QStringLiteral("G:/")).exists() ? QStringLiteral("G:/") : QDir::homePath();
	const QString selected =
		QFileDialog::getExistingDirectory(this, QStringLiteral("Add Asset Library Folder"), initial);
	const QString normalized = NormalizePath(selected);
	if (normalized.isEmpty()) {
		return;
	}
	if (!roots.contains(normalized, Qt::CaseInsensitive)) {
		roots.push_back(normalized);
	}
	SaveRoots();
	searchField->clear();
	behaviorFilter->setCurrentIndex(0);
	bankFilter->setCurrentIndex(0);
	RebuildRootSelector();
	rootsSelector->setCurrentIndex(rootsSelector->findData(normalized));
	StartScan();
}

void TempestAssetVault::RemoveRootFolder()
{
	const QString selected = rootsSelector->currentData().toString();
	if (selected.isEmpty()) {
		SetStatus(QStringLiteral("SELECT A FOLDER TO REMOVE"), true);
		return;
	}
	if (selected.compare(managedRoot, Qt::CaseInsensitive) == 0) {
		SetStatus(QStringLiteral("BUILT-IN ASSETS CANNOT BE REMOVED"), true);
		return;
	}
	for (int index = 0; index < roots.size(); ++index) {
		if (roots[index].compare(selected, Qt::CaseInsensitive) == 0) {
			roots.removeAt(index);
			break;
		}
	}
	SaveRoots();
	behaviorFilter->setCurrentIndex(0);
	bankFilter->setCurrentIndex(0);
	RebuildRootSelector();
	StartScan();
}

void TempestAssetVault::StartScan()
{
	watcherDebounce.stop();
	scanTimer.stop();
	iterator.reset();
	assets.clear();
	scannedPaths.clear();
	scanRootIndex = 0;
	scanning = !roots.isEmpty();
	RebuildAssetList();
	if (!scanning) {
		RefreshWatchPaths();
		SetStatus(QStringLiteral("ADD AN ASSET FOLDER TO BEGIN INDEXING"));
		return;
	}
	SetStatus(QStringLiteral("INDEXING ASSET LIBRARY // 0 FILES"));
	scanTimer.start();
}

void TempestAssetVault::ScanBatch()
{
	constexpr int BatchSize = 250;
	int processed = 0;
	static const QStringList filters = SupportedAssetFilters();
	while (processed < BatchSize && scanRootIndex < roots.size()) {
		if (!iterator) {
			iterator = std::make_unique<QDirIterator>(roots[scanRootIndex], filters, QDir::Files,
								  QDirIterator::Subdirectories);
		}
		if (iterator->hasNext()) {
			const QString path = NormalizePath(iterator->next());
			++processed;
			const QString pathKey = path.toCaseFolded();
			if (scannedPaths.contains(pathKey)) {
				continue;
			}
			scannedPaths.insert(pathKey);
			const QFileInfo info(path);
			if (info.fileName().compare(QStringLiteral("telemetry.json"), Qt::CaseInsensitive) == 0) {
				continue;
			}
			const AssetKind kind = KindForFile(info);
			const bool browserAsset = kind == AssetKind::Browser;
			const bool textAsset = kind == AssetKind::Text;
			const QByteArray html = browserAsset ? HtmlPreview(path) : QByteArray();
			const QString behavior = IsStaticHtml(info, html)       ? StaticBehavior
						 : IsAudioReactiveHtml(info, html) ? AudioReactiveBehavior
									   : OtherBehavior;
			QString defaultBank = QStringLiteral("UNASSIGNED");
			if (roots[scanRootIndex].compare(managedRoot, Qt::CaseInsensitive) == 0) {
				defaultBank = behavior == AudioReactiveBehavior ? AudioReactiveBehavior
					      : behavior == StaticBehavior       ? StaticBehavior
					      : textAsset                     ? QStringLiteral("TEXT")
					      : kind == AssetKind::Media &&
							      HasExtension(AudioExtensions, info.suffix())
						      ? QStringLiteral("ALERT")
						      : QStringLiteral("OVERLAY");
			}
			assets.push_back({path, roots[scanRootIndex], info.fileName(), FriendlyAssetName(info, html),
					  banks.value(path, defaultBank), behavior, info.size()});
		} else {
			iterator.reset();
			++scanRootIndex;
		}
	}
	SetStatus(QStringLiteral("INDEXING ASSET LIBRARY // %1 FILES").arg(assets.size()));
	if (scanRootIndex < roots.size()) {
		return;
	}

	scanTimer.stop();
	iterator.reset();
	scanning = false;
	std::sort(assets.begin(), assets.end(), [](const Asset &a, const Asset &b) {
		const int rootOrder = a.root.compare(b.root, Qt::CaseInsensitive);
		return rootOrder == 0 ? a.displayName.compare(b.displayName, Qt::CaseInsensitive) < 0 : rootOrder < 0;
	});
	RebuildAssetList();
	RefreshWatchPaths();
	SetStatus(QStringLiteral("LIBRARY READY // %1 ASSET%2")
			  .arg(assets.size())
			  .arg(assets.size() == 1 ? QString() : QStringLiteral("S")));
}

void TempestAssetVault::ScheduleRescan(const QString &changedPath)
{
	(void)changedPath;
	if (!watcherDebounce.isActive()) {
		SetStatus(QStringLiteral("LIBRARY CHANGE DETECTED // REFRESH PENDING"));
	}
	watcherDebounce.start();
}

void TempestAssetVault::RefreshWatchPaths()
{
	if (!directoryWatcher) {
		return;
	}
	const QStringList watchedDirectories = directoryWatcher->directories();
	const QStringList watchedFiles = directoryWatcher->files();
	if (!watchedDirectories.isEmpty()) {
		directoryWatcher->removePaths(watchedDirectories);
	}
	if (!watchedFiles.isEmpty()) {
		directoryWatcher->removePaths(watchedFiles);
	}

	constexpr int MaximumWatchDirectories = 2048;
	QStringList paths;
	for (const QString &root : roots) {
		if (!QDir(root).exists()) {
			continue;
		}
		paths.push_back(root);
		QDirIterator directories(root, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
		while (directories.hasNext() && paths.size() < MaximumWatchDirectories) {
			paths.push_back(NormalizePath(directories.next()));
		}
		if (paths.size() >= MaximumWatchDirectories) {
			break;
		}
	}
	paths.removeDuplicates();
	if (!paths.isEmpty()) {
		directoryWatcher->addPaths(paths);
	}
}

void TempestAssetVault::RebuildAssetList()
{
	const QString selectedPath = SelectedAsset() ? SelectedAsset()->path : QString();
	const QString search = searchField->text().trimmed();
	const QStringList searchTerms = search.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
	const QString root = rootsSelector->currentData().toString();
	const QString behavior = behaviorFilter->currentData().toString();
	const QString bank = bankFilter->currentData().toString();
	QSignalBlocker blocker(assetList);
	assetList->clear();
	QHash<QString, QVector<int>> groupedAssets;
	for (int index = 0; index < assets.size(); ++index) {
		const Asset &asset = assets[index];
		if (!root.isEmpty() && asset.root.compare(root, Qt::CaseInsensitive) != 0) {
			continue;
		}
		if (!bank.isEmpty() && asset.bank != bank) {
			continue;
		}
		if (!behavior.isEmpty() && asset.behavior != behavior) {
			continue;
		}
		const QFileInfo info(asset.path);
		const QString kindName = KindName(KindForFile(info), info);
		QString searchable = QStringLiteral("%1 %2 %3 %4 %5")
					     .arg(asset.name, asset.displayName, asset.path, kindName, asset.bank);
		searchable += QLatin1Char(' ') + asset.behavior;
		const bool matchesSearch = std::all_of(searchTerms.cbegin(), searchTerms.cend(),
						       [&searchable](const QString &term) {
							       return searchable.contains(term, Qt::CaseInsensitive);
						       });
		if (!matchesSearch) {
			continue;
		}
		groupedAssets[asset.behavior].push_back(index);
	}

	const QStringList groupOrder = {AudioReactiveBehavior, StaticBehavior, OtherBehavior};
	for (const QString &group : groupOrder) {
		const QVector<int> indices = groupedAssets.value(group);
		if (indices.isEmpty())
			continue;
		auto *header = new QListWidgetItem(QStringLiteral("%1  //  %2").arg(group).arg(indices.size()), assetList);
		header->setData(Qt::UserRole, -1);
		header->setFlags(Qt::NoItemFlags);
		QFont headerFont = header->font();
		headerFont.setBold(true);
		header->setFont(headerFont);
		header->setForeground(group == AudioReactiveBehavior ? QColor(QStringLiteral("#45D9FF"))
								: group == StaticBehavior
									  ? QColor(QStringLiteral("#B7C4CE"))
									  : QColor(QStringLiteral("#748FA4")));
		for (const int index : indices) {
			const Asset &asset = assets[index];
			const QFileInfo info(asset.path);
			const QString kindName = KindName(KindForFile(info), info);
			auto *item = new QListWidgetItem(asset.displayName, assetList);
			item->setText(QStringLiteral("[%1]  %2")
					      .arg(asset.behavior == AudioReactiveBehavior ? QStringLiteral("AUDIO")
						   : asset.behavior == StaticBehavior ? QStringLiteral("STATIC")
									      : kindName,
						   asset.displayName));
			item->setData(Qt::UserRole, index);
			const QString tooltip = QStringLiteral("%1\n%2 // %3\n%4").arg(
				asset.displayName, kindName, asset.bank, QDir::toNativeSeparators(asset.path));
			item->setToolTip(QStringLiteral("%1\n%2").arg(asset.behavior, tooltip));
			item->setData(Qt::AccessibleDescriptionRole,
				      QStringLiteral("%1, %2, %3, %4")
					      .arg(asset.behavior, kindName, asset.bank, FormatBytes(asset.bytes)));
			if (asset.path == selectedPath)
				assetList->setCurrentItem(item);
		}
	}
	if (assetList->currentRow() < 0 && assetList->count() > 0) {
		for (int row = 0; row < assetList->count(); ++row) {
			if (assetList->item(row)->data(Qt::UserRole).toInt() >= 0) {
				assetList->setCurrentRow(row);
				break;
			}
		}
	}
	SelectAsset();
	if (!scanning) {
		if (assetList->count() > 0) {
			const int visibleAssets = groupedAssets.value(AudioReactiveBehavior).size() +
						  groupedAssets.value(StaticBehavior).size() +
						  groupedAssets.value(OtherBehavior).size();
			QString summary = QStringLiteral("SHOWING %1 OF %2 ASSETS").arg(visibleAssets).arg(assets.size());
			summary += QStringLiteral(" // %1 AUDIO // %2 STATIC")
					   .arg(groupedAssets.value(AudioReactiveBehavior).size())
					   .arg(groupedAssets.value(StaticBehavior).size());
			SetStatus(summary);
		} else if (!search.isEmpty() || !bank.isEmpty() || !behavior.isEmpty()) {
			detailLabel->setText(QStringLiteral("NO ASSETS MATCH THIS SEARCH OR TAG"));
			SetStatus(QStringLiteral("NO ASSETS MATCH CURRENT FILTERS"));
		} else if (!root.isEmpty()) {
			detailLabel->setText(QStringLiteral("NO SUPPORTED ASSETS FOUND IN THIS FOLDER"));
			SetStatus(QStringLiteral("THIS FOLDER HAS NO SUPPORTED ASSETS"));
		} else {
			SetStatus(QStringLiteral("LIBRARY EMPTY"));
		}
	}
}

const TempestAssetVault::Asset *TempestAssetVault::SelectedAsset() const
{
	if (!assetList || !assetList->currentItem()) {
		return nullptr;
	}
	const int index = assetList->currentItem()->data(Qt::UserRole).toInt();
	return index >= 0 && index < assets.size() ? &assets[index] : nullptr;
}

void TempestAssetVault::SelectAsset()
{
	const Asset *asset = SelectedAsset();
	loadButton->setEnabled(asset != nullptr);
	const QFileInfo info(asset ? asset->path : QString());
	const AssetKind kind = asset ? KindForFile(info) : AssetKind::Text;
	const bool supportsFont = asset && kind == AssetKind::Browser;
	assetFontSelector->setEnabled(supportsFont);
	if (supportsFont) {
		QSignalBlocker fontBlocker(assetFontSelector);
		assetFontSelector->setCurrentFont(
			QFont(assetFonts.value(asset->path, QStringLiteral("Segoe UI"))));
	}
	const bool supportsStaticColor = supportsFont && asset->behavior == StaticBehavior;
	staticColorButton->setEnabled(supportsStaticColor);
	UpdateStaticColorButton(supportsStaticColor
				? assetColors.value(asset->path, QStringLiteral("#45D9FF"))
				: QStringLiteral("#45D9FF"));
	queueButton->setEnabled(asset && kind == AssetKind::Media);
	loopOnBus->setEnabled(asset && kind == AssetKind::Media);
	if (!asset) {
		loadButton->setText(QStringLiteral("SELECT AN ASSET"));
	} else if (kind == AssetKind::Image) {
		loadButton->setText(QStringLiteral("ADD IMAGE"));
	} else if (kind == AssetKind::Media) {
		loadButton->setText(QStringLiteral("ADD MEDIA"));
	} else if (kind == AssetKind::Browser) {
		loadButton->setText(QStringLiteral("ADD OVERLAY"));
	} else {
		loadButton->setText(QStringLiteral("OPEN FILE"));
	}
	if (!asset) {
		detailLabel->setText(scanning ? QStringLiteral("INDEXING...") : QStringLiteral("NO ASSET SELECTED"));
		detailLabel->setToolTip(QString());
		return;
	}
	detailLabel->setText(QStringLiteral("%1\n%2\n%3 // %4 // %5")
				     .arg(asset->displayName, asset->behavior, KindName(kind, info), asset->bank,
					  FormatBytes(asset->bytes)));
	detailLabel->setToolTip(QDir::toNativeSeparators(asset->path));
	const int bankIndex = assignBankSelector->findData(asset->bank);
	if (bankIndex >= 0) {
		QSignalBlocker blocker(assignBankSelector);
		assignBankSelector->setCurrentIndex(bankIndex);
	}
}

void TempestAssetVault::ChangeSelectedFont()
{
	const Asset *asset = SelectedAsset();
	if (!asset || KindForFile(QFileInfo(asset->path)) != AssetKind::Browser || !assetFontSelector)
		return;
	const QString family = assetFontSelector->currentFont().family().trimmed();
	if (family.isEmpty())
		return;
	assetFonts.insert(asset->path, family);
	SaveFonts();
	RefreshExistingBrowserStyle(asset->path);
	SetStatus(QStringLiteral("FONT SAVED // %1 // %2").arg(asset->displayName.toUpper(), family.toUpper()));
}

void TempestAssetVault::ChooseSelectedColor()
{
	const Asset *asset = SelectedAsset();
	if (!asset || asset->behavior != StaticBehavior ||
	    KindForFile(QFileInfo(asset->path)) != AssetKind::Browser || !staticColorButton) {
		return;
	}
	const QColor current(assetColors.value(asset->path, QStringLiteral("#45D9FF")));
	const QColor chosen = QColorDialog::getColor(current, this, QStringLiteral("Static Element Color"),
					      QColorDialog::DontUseNativeDialog);
	if (!chosen.isValid())
		return;
	const QString color = chosen.name(QColor::HexRgb).toUpper();
	assetColors.insert(asset->path, color);
	SaveColors();
	UpdateStaticColorButton(color);
	RefreshExistingBrowserStyle(asset->path);
	SetStatus(QStringLiteral("STATIC COLOR SAVED // %1 // %2").arg(asset->displayName.toUpper(), color));
}

void TempestAssetVault::RefreshExistingBrowserStyle(const QString &filePath)
{
	const QString sourceName = QStringLiteral("Tempest Vault // %1").arg(QFileInfo(filePath).completeBaseName());
	OBSSourceAutoRelease source = obs_get_source_by_name(sourceName.toUtf8().constData());
	if (!source || strcmp(obs_source_get_unversioned_id(source), "browser_source") != 0)
		return;
	OBSDataAutoRelease settings = obs_source_get_settings(source);
	const QByteArray css = BrowserCssForAsset(filePath).toUtf8();
	obs_data_set_string(settings, "css", css.constData());
	obs_source_update(source, settings);
}

void TempestAssetVault::UpdateStaticColorButton(const QString &color)
{
	if (!staticColorButton)
		return;
	const QColor swatch(color);
	const QString normalized = swatch.isValid() ? swatch.name(QColor::HexRgb).toUpper()
						  : QStringLiteral("#45D9FF");
	const QColor normalizedColor(normalized);
	const QString foreground = normalizedColor.lightness() > 145 ? QStringLiteral("#031019")
								     : QStringLiteral("#F4FBFF");
	staticColorButton->setText(normalized);
	staticColorButton->setStyleSheet(
		QStringLiteral("QPushButton{background:%1;color:%2;border:1px solid %1;}"
			       "QPushButton:hover{border-color:#ffffff;}"
			       "QPushButton:disabled{background:#091721;color:#40576a;border-color:#172d3d;}")
			.arg(normalized, foreground));
}

void TempestAssetVault::AssignBank()
{
	const Asset *selected = SelectedAsset();
	if (!selected) {
		return;
	}
	const QString path = selected->path;
	const QString bank = assignBankSelector->currentData().toString();
	banks.insert(path, bank);
	for (Asset &asset : assets) {
		if (asset.path == path) {
			asset.bank = bank;
			break;
		}
	}
	SaveBanks();
	RebuildAssetList();
	SetStatus(QStringLiteral("TAG SET // %1").arg(bank == QStringLiteral("UNASSIGNED") ? QStringLiteral("NO TAG") : bank));
}

QString TempestAssetVault::EnsureAssetBus(const QString &filePath, bool playNow)
{
	if (!main) {
		return {};
	}
	OBSScene scene = main->GetCurrentScene();
	if (!scene) {
		SetStatus(QStringLiteral("ASSET BUS FAILED // NO ACTIVE SCENE"), true);
		return {};
	}

	OBSSourceAutoRelease source = obs_get_source_by_name(AssetBusName);
	bool created = false;
	if (source) {
		if (strcmp(obs_source_get_unversioned_id(source), "ffmpeg_source") != 0) {
			SetStatus(QStringLiteral("ASSET BUS NAME IS USED BY A NON-MEDIA SOURCE"), true);
			return {};
		}
	} else {
		const char *sourceType = obs_get_latest_input_type_id("ffmpeg_source");
		if (!sourceType) {
			SetStatus(QStringLiteral("ASSET BUS FAILED // MEDIA SOURCE MODULE UNAVAILABLE"), true);
			return {};
		}
		OBSDataAutoRelease settings = obs_data_create();
		obs_data_set_bool(settings, "is_local_file", true);
		obs_data_set_string(settings, "local_file", filePath.toUtf8().constData());
		obs_data_set_bool(settings, "looping", loopOnBus->isChecked());
		obs_data_set_bool(settings, "restart_on_activate", true);
		obs_data_set_bool(settings, "clear_on_media_end", true);
		obs_data_set_bool(settings, "close_when_inactive", false);
		source = obs_source_create(sourceType, AssetBusName, settings, nullptr);
		created = source != nullptr;
		if (!source) {
			SetStatus(QStringLiteral("ASSET BUS CREATION FAILED"), true);
			return {};
		}
	}

	if (!obs_scene_find_source_recursive(scene, AssetBusName)) {
		obs_scene_add(scene, source);
	}
	const QString uuid = QString::fromUtf8(obs_source_get_uuid(source));
	if (playNow || created) {
		TempestMediaBay::LoadMediaFile(uuid, filePath, loopOnBus->isChecked(), playNow);
	}
	if (!playNow) {
		obs_source_media_stop(source);
	}
	main->SaveProject();
	if (mediaBay) {
		mediaBay->SelectSourceUuid(uuid);
	}
	return uuid;
}

QString TempestAssetVault::EnsureImageAsset(const QString &filePath)
{
	if (!main) {
		return {};
	}
	OBSScene scene = main->GetCurrentScene();
	if (!scene) {
		SetStatus(QStringLiteral("IMAGE ELEMENT FAILED // NO ACTIVE SCENE"), true);
		return {};
	}

	const QString sourceName = QStringLiteral("Tempest Vault // %1").arg(QFileInfo(filePath).completeBaseName());
	OBSSourceAutoRelease source = obs_get_source_by_name(sourceName.toUtf8().constData());
	bool created = false;
	OBSDataAutoRelease settings = obs_data_create();
	obs_data_set_string(settings, "file", QDir::toNativeSeparators(filePath).toUtf8().constData());
	if (source) {
		if (strcmp(obs_source_get_unversioned_id(source), "image_source") != 0) {
			SetStatus(QStringLiteral("IMAGE ELEMENT NAME IS USED BY ANOTHER SOURCE TYPE"), true);
			return {};
		}
		obs_source_update(source, settings);
	} else {
		const char *sourceType = obs_get_latest_input_type_id("image_source");
		if (!sourceType) {
			SetStatus(QStringLiteral("IMAGE ELEMENT FAILED // IMAGE MODULE UNAVAILABLE"), true);
			return {};
		}
		source = obs_source_create(sourceType, sourceName.toUtf8().constData(), settings, nullptr);
		created = source != nullptr;
	}
	if (!source) {
		return {};
	}

	obs_sceneitem_t *item = obs_scene_find_source_recursive(scene, sourceName.toUtf8().constData());
	if (!item) {
		item = obs_scene_add(scene, source);
		obs_video_info video{};
		const uint32_t width = obs_source_get_width(source);
		const uint32_t height = obs_source_get_height(source);
		if (item && width > 0 && height > 0 && obs_get_video_info(&video)) {
			vec2 position{(float(video.base_width) - float(width)) / 2.0f,
				      (float(video.base_height) - float(height)) / 2.0f};
			obs_sceneitem_set_pos(item, &position);
		}
	}
	main->SaveProject();
	return created ? QStringLiteral("created") : QStringLiteral("updated");
}

QString TempestAssetVault::EnsureMediaAsset(const QString &filePath)
{
	if (!main) {
		return {};
	}
	OBSScene scene = main->GetCurrentScene();
	if (!scene) {
		SetStatus(QStringLiteral("MEDIA ELEMENT FAILED // NO ACTIVE SCENE"), true);
		return {};
	}

	const QString sourceName = QStringLiteral("Tempest Vault // %1").arg(QFileInfo(filePath).completeBaseName());
	OBSSourceAutoRelease source = obs_get_source_by_name(sourceName.toUtf8().constData());
	bool created = false;
	OBSDataAutoRelease settings = obs_data_create();
	obs_data_set_bool(settings, "is_local_file", true);
	obs_data_set_string(settings, "local_file", QDir::toNativeSeparators(filePath).toUtf8().constData());
	obs_data_set_bool(settings, "looping", loopOnBus->isChecked());
	obs_data_set_bool(settings, "restart_on_activate", true);
	obs_data_set_bool(settings, "clear_on_media_end", false);
	obs_data_set_bool(settings, "close_when_inactive", false);
	if (source) {
		if (strcmp(obs_source_get_unversioned_id(source), "ffmpeg_source") != 0) {
			SetStatus(QStringLiteral("MEDIA ELEMENT NAME IS USED BY ANOTHER SOURCE TYPE"), true);
			return {};
		}
		obs_source_update(source, settings);
	} else {
		const char *sourceType = obs_get_latest_input_type_id("ffmpeg_source");
		if (!sourceType) {
			SetStatus(QStringLiteral("MEDIA ELEMENT FAILED // MEDIA MODULE UNAVAILABLE"), true);
			return {};
		}
		source = obs_source_create(sourceType, sourceName.toUtf8().constData(), settings, nullptr);
		created = source != nullptr;
	}
	if (!source) {
		return {};
	}

	obs_sceneitem_t *item = obs_scene_find_source_recursive(scene, sourceName.toUtf8().constData());
	if (!item) {
		item = obs_scene_add(scene, source);
		obs_video_info video{};
		const uint32_t width = obs_source_get_width(source);
		const uint32_t height = obs_source_get_height(source);
		if (item && width > 0 && height > 0 && obs_get_video_info(&video)) {
			vec2 position{(float(video.base_width) - float(width)) / 2.0f,
				      (float(video.base_height) - float(height)) / 2.0f};
			obs_sceneitem_set_pos(item, &position);
		}
	}
	obs_source_media_restart(source);
	main->SaveProject();
	if (mediaBay) {
		mediaBay->SelectSourceUuid(QString::fromUtf8(obs_source_get_uuid(source)));
	}
	return created ? QStringLiteral("created") : QStringLiteral("updated");
}

QString TempestAssetVault::BrowserCssForAsset(const QString &filePath) const
{
	QString family = assetFonts.value(filePath, QStringLiteral("Segoe UI"));
	family.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
	family.replace(QLatin1Char('"'), QStringLiteral("\\\""));
	QString rootVariables = QStringLiteral("--tempest-font:\"%1\"!important;").arg(family);
	const QColor savedColor(assetColors.value(filePath));
	if (savedColor.isValid()) {
		const QString color = savedColor.name(QColor::HexRgb).toUpper();
		rootVariables += QStringLiteral(
			"--tempest-static-color:%1;--cyan:var(--tempest-static-color)!important;"
			"--accent:var(--tempest-static-color)!important;"
			"--ice:color-mix(in srgb,var(--tempest-static-color) 34%,white)!important;"
			"--blue:color-mix(in srgb,var(--tempest-static-color) 68%,#06101a)!important;"
			"--deep:color-mix(in srgb,var(--tempest-static-color) 24%,#02070b)!important;"
			"--muted:color-mix(in srgb,var(--tempest-static-color) 42%,#7f8b96)!important;"
			"--panel:color-mix(in srgb,var(--tempest-static-color) 8%,rgba(4,14,23,.9))!important;"
			"--text-color:color-mix(in srgb,var(--tempest-static-color) 34%,white)!important;"
			"--lineAccent:var(--tempest-static-color)!important;")
				.arg(color);
	}
	return QStringLiteral(
		       ":root{%1}body{background-color:rgba(0,0,0,0);overflow:hidden;"
		       "font-family:var(--tempest-font),Arial,sans-serif!important;}button,input,textarea,select{"
		       "font-family:var(--tempest-font),Arial,sans-serif!important;}")
		.arg(rootVariables);
}

QString TempestAssetVault::EnsureBrowserAsset(const QString &filePath)
{
	if (!main) {
		return {};
	}
	QFile file(filePath);
	int width = 1920;
	int height = 1080;
	int targetCanvasWidth = 0;
	int targetCanvasHeight = 0;
	bool containsAudio = false;
	bool portraitAsset = false;
	if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		const QString html = QString::fromUtf8(file.read(262144));
		containsAudio = html.contains(QStringLiteral("<audio"), Qt::CaseInsensitive);
		portraitAsset = QRegularExpression(
					QStringLiteral(
						"<meta\\s+name=[\\\"']tempest-orientation[\\\"']\\s+content=[\\\"']portrait[\\\"']"),
					QRegularExpression::CaseInsensitiveOption)
					.match(html)
					.hasMatch();
		const QRegularExpressionMatch size =
			QRegularExpression(
				QStringLiteral(
					"<meta\\s+name=[\\\"']tempest-size[\\\"']\\s+content=[\\\"'](\\d+)x(\\d+)[\\\"']"),
				QRegularExpression::CaseInsensitiveOption)
				.match(html);
		if (size.hasMatch()) {
			width = std::clamp(size.captured(1).toInt(), 64, 4096);
			height = std::clamp(size.captured(2).toInt(), 64, 4096);
		}
	}

	OBSScene scene;
	if (portraitAsset) {
		calldata_t callData;
		calldata_init(&callData);
		// Zero dimensions select the active Tempest Portrait canvas regardless of
		// whether the user runs it at 1080x1920 or 720x1280.
		calldata_set_int(&callData, "width", 0);
		calldata_set_int(&callData, "height", 0);
		QString sceneName;
		if (proc_handler_call(obs_get_proc_handler(), "tempest_vertical_get_scene", &callData)) {
			const char *name = calldata_string(&callData, "scene");
			if (name)
					sceneName = QString::fromUtf8(name);
		}
		if (proc_handler_call(obs_get_proc_handler(), "tempest_vertical_get_video", &callData)) {
			video_t *video = static_cast<video_t *>(calldata_ptr(&callData, "video"));
			if (video) {
				targetCanvasWidth = int(video_output_get_width(video));
				targetCanvasHeight = int(video_output_get_height(video));
			}
		}
		calldata_free(&callData);
		if (targetCanvasWidth <= 0 || targetCanvasHeight <= 0) {
			targetCanvasWidth = 1080;
			targetCanvasHeight = 1920;
		}
		if (!sceneName.isEmpty()) {
			OBSSourceAutoRelease sceneSource = obs_get_source_by_name(sceneName.toUtf8().constData());
			if (sceneSource)
				scene = obs_scene_from_source(sceneSource);
		}
		if (!scene) {
			SetStatus(QStringLiteral("PORTRAIT ELEMENT FAILED // OPEN OR CREATE A PORTRAIT SCENE"), true);
			return {};
		}
	} else {
		scene = main->GetCurrentScene();
		if (!scene) {
			SetStatus(QStringLiteral("BROWSER ELEMENT FAILED // NO ACTIVE SCENE"), true);
			return {};
		}
	}

	const QString sourceName = QStringLiteral("Tempest Vault // %1").arg(QFileInfo(filePath).completeBaseName());
	OBSSourceAutoRelease source = obs_get_source_by_name(sourceName.toUtf8().constData());
	bool created = false;
	OBSDataAutoRelease settings = obs_data_create();
	obs_data_set_bool(settings, "is_local_file", true);
	obs_data_set_string(settings, "local_file", QDir::toNativeSeparators(filePath).toUtf8().constData());
	obs_data_set_int(settings, "width", width);
	obs_data_set_int(settings, "height", height);
	obs_data_set_bool(settings, "fps_custom", true);
	obs_data_set_int(settings, "fps", 30);
	obs_data_set_bool(settings, "shutdown", true);
	obs_data_set_bool(settings, "restart_when_active", false);
	// Audio-bearing Vault elements (including the internal SHR radio) belong in
	// the OBS mixer.  This makes them available to Audio Reactor and keeps their
	// volume/mute state under Broadcast control.
	obs_data_set_bool(settings, "reroute_audio", containsAudio);
	const QByteArray browserCss = BrowserCssForAsset(filePath).toUtf8();
	obs_data_set_string(settings, "css", browserCss.constData());
	if (source) {
		if (strcmp(obs_source_get_unversioned_id(source), "browser_source") != 0) {
			SetStatus(QStringLiteral("BROWSER ELEMENT NAME IS USED BY ANOTHER SOURCE TYPE"), true);
			return {};
		}
		obs_source_update(source, settings);
	} else {
		const char *sourceType = obs_get_latest_input_type_id("browser_source");
		if (!sourceType) {
			return {};
		}
		source = obs_source_create(sourceType, sourceName.toUtf8().constData(), settings, nullptr);
		created = source != nullptr;
	}
	if (!source) {
		return {};
	}
	obs_sceneitem_t *item = obs_scene_find_source_recursive(scene, sourceName.toUtf8().constData());
	if (!item) {
		item = obs_scene_add(scene, source);
		obs_video_info video{};
		if (item && (portraitAsset || obs_get_video_info(&video))) {
			const float canvasWidth = portraitAsset ? float(targetCanvasWidth) : float(video.base_width);
			const float canvasHeight = portraitAsset ? float(targetCanvasHeight) : float(video.base_height);
			const float scale = portraitAsset ? std::min(canvasWidth / 1080.0f, canvasHeight / 1920.0f) : 1.0f;
			vec2 itemScale{scale, scale};
			vec2 position{(canvasWidth - float(width) * scale) / 2.0f,
				      (canvasHeight - float(height) * scale) / 2.0f};
			obs_sceneitem_set_scale(item, &itemScale);
			obs_sceneitem_set_pos(item, &position);
		}
	}
	main->SaveProject();
	return created ? QStringLiteral("created") : QStringLiteral("updated");
}

void TempestAssetVault::LoadSelectedAsset()
{
	const Asset *asset = SelectedAsset();
	if (!asset) {
		return;
	}
	const QFileInfo info(asset->path);
	const AssetKind kind = KindForFile(info);
	if (kind == AssetKind::Text) {
		if (QDesktopServices::openUrl(QUrl::fromLocalFile(asset->path))) {
			SetStatus(QStringLiteral("TEXT ASSET OPENED // %1").arg(asset->name.toUpper()));
		} else {
			SetStatus(QStringLiteral("TEXT ASSET COULD NOT BE OPENED"), true);
		}
		return;
	}
	if (kind == AssetKind::Browser) {
		const QString result = EnsureBrowserAsset(asset->path);
		if (!result.isEmpty()) {
			SetStatus(
				QStringLiteral("BROWSER ELEMENT %1 // %2").arg(result.toUpper(), asset->name.toUpper()));
		}
		return;
	}
	if (kind == AssetKind::Image) {
		const QString result = EnsureImageAsset(asset->path);
		if (!result.isEmpty()) {
			SetStatus(
				QStringLiteral("IMAGE ELEMENT %1 // %2").arg(result.toUpper(), asset->name.toUpper()));
		}
		return;
	}
	const QString result = EnsureMediaAsset(asset->path);
	if (!result.isEmpty()) {
		SetStatus(QStringLiteral("MEDIA ELEMENT %1 // %2").arg(result.toUpper(), asset->name.toUpper()));
	}
}

void TempestAssetVault::AddSelectedToSequence()
{
	const Asset *asset = SelectedAsset();
	if (!asset || !director) {
		return;
	}
	if (KindForFile(QFileInfo(asset->path)) != AssetKind::Media) {
		SetStatus(QStringLiteral("ONLY VIDEO OR AUDIO ASSETS CAN BE ADDED TO A SEQUENCE"), true);
		return;
	}
	const QString path = asset->path;
	const QString name = QFileInfo(path).completeBaseName();
	const QString uuid = EnsureAssetBus(path, false);
	if (uuid.isEmpty()) {
		return;
	}
	if (director->AddAssetCue(path, name, uuid)) {
		SetStatus(QStringLiteral("SEQUENCE CUE CREATED // %1").arg(name.toUpper()));
	}
}

void TempestAssetVault::OpenSelectedFolder()
{
	const Asset *asset = SelectedAsset();
	if (asset) {
		QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(asset->path).absolutePath()));
	}
}

void TempestAssetVault::SetStatus(const QString &message, bool error)
{
	statusLabel->setText(message);
	statusLabel->setStyleSheet(QStringLiteral("color: %1; background: transparent;")
					   .arg(error ? QStringLiteral("#ff799c") : QStringLiteral("#45d9ff")));
}

QString TempestAssetVault::NormalizePath(const QString &path)
{
	return path.isEmpty() ? QString() : QDir::cleanPath(QFileInfo(path).absoluteFilePath());
}

QString TempestAssetVault::FormatBytes(qint64 bytes)
{
	if (bytes >= 1024LL * 1024LL * 1024LL) {
		return QStringLiteral("%1 GB").arg(bytes / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
	}
	if (bytes >= 1024LL * 1024LL) {
		return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
	}
	return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
}
