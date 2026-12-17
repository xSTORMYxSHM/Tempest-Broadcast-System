#pragma once

#include "OBSDock.hpp"

#include <QHash>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>

#include <memory>

class QCheckBox;
class QComboBox;
class QDirIterator;
class QFileSystemWatcher;
class QFontComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class OBSBasic;
class TempestMediaBay;
class TempestSequenceDirector;

class TempestAssetVault : public OBSDock {
	Q_OBJECT

public:
	TempestAssetVault(OBSBasic *main, TempestSequenceDirector *director, TempestMediaBay *mediaBay,
			  QWidget *parent = nullptr);
	~TempestAssetVault() override;

private slots:
	void AddRootFolder();
	void RemoveRootFolder();
	void StartScan();
	void ScanBatch();
	void RebuildAssetList();
	void SelectAsset();
	void AssignBank();
	void ChangeSelectedFont();
	void ChooseSelectedColor();
	void LoadSelectedAsset();
	void AddSelectedToSequence();
	void OpenSelectedFolder();
	void ScheduleRescan(const QString &changedPath);

private:
	struct Asset {
		QString path;
		QString root;
		QString name;
		QString displayName;
		QString bank;
		QString behavior;
		qint64 bytes = 0;
	};

	void BuildInterface();
	void LoadState();
	void SaveRoots();
	void SaveBanks();
	void SaveFonts();
	void SaveColors();
	void RebuildRootSelector();
	void RefreshWatchPaths();
	const Asset *SelectedAsset() const;
	QString EnsureAssetBus(const QString &filePath, bool playNow);
	QString EnsureImageAsset(const QString &filePath);
	QString EnsureMediaAsset(const QString &filePath);
	QString EnsureBrowserAsset(const QString &filePath);
	QString BrowserCssForAsset(const QString &filePath) const;
	void RefreshExistingBrowserStyle(const QString &filePath);
	void UpdateStaticColorButton(const QString &color);
	void SetStatus(const QString &message, bool error = false);
	static QString NormalizePath(const QString &path);
	static QString FormatBytes(qint64 bytes);

	QPointer<OBSBasic> main;
	QPointer<TempestSequenceDirector> director;
	QPointer<TempestMediaBay> mediaBay;
	QPointer<QComboBox> rootsSelector;
	QPointer<QLineEdit> searchField;
	QPointer<QComboBox> behaviorFilter;
	QPointer<QComboBox> bankFilter;
	QPointer<QListWidget> assetList;
	QPointer<QLabel> detailLabel;
	QPointer<QLabel> statusLabel;
	QPointer<QComboBox> assignBankSelector;
	QPointer<QFontComboBox> assetFontSelector;
	QPointer<QPushButton> staticColorButton;
	QPointer<QCheckBox> loopOnBus;
	QPointer<QPushButton> loadButton;
	QPointer<QPushButton> queueButton;
	QPointer<QFileSystemWatcher> directoryWatcher;
	QTimer scanTimer;
	QTimer watcherDebounce;
	QStringList roots;
	QString managedRoot;
	QHash<QString, QString> banks;
	QHash<QString, QString> assetFonts;
	QHash<QString, QString> assetColors;
	QSet<QString> scannedPaths;
	QVector<Asset> assets;
	std::unique_ptr<QDirIterator> iterator;
	int scanRootIndex = 0;
	bool scanning = false;
};
