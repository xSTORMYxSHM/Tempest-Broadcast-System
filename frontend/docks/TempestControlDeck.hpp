#pragma once

#include "OBSDock.hpp"
#include "TempestVisualProfile.hpp"

#include <obs.h>
#include <QJsonObject>
#include <QString>

class QComboBox;
class QFileSystemWatcher;
class QFontComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTimer;

class TempestControlDeck : public OBSDock {
	Q_OBJECT

public:
	explicit TempestControlDeck(QWidget *parent = nullptr);
	void ActivateMode(const QString &modeId, bool beginCountdown = false);
	void UpdateOverlayText(const QString &modeId, const QString &transmission, const QString &status,
			       const QString &messages);

private slots:
	void ChangeOverlayMode(int index);
	void QueueOverlayRender();
	void RenderOverlay();
	void StartCountdown();
	void ResetCountdown();
	void UpdateCountdownPreview();
	void CreateOrUpdateSource();
	void CreateOrUpdateStartingScreen();
	void CreateOrUpdateCountdownTimer();
	void ChooseTextColor();
	void ComposeRotationMessage();
	void OpenRotationLibrary();
	void OpenMessageVariables();
	void ChangeContentProfile(int index);
	void NewContentProfile();
	void DuplicateContentProfile();
	void OpenContentProfileFolder();
	void OpenVisualProfileFolder();

private:
	void BuildInterface();
	void LoadState();
	void SaveState();
	void LoadModeState(const QString &mode);
	void SaveModeState(const QString &mode);
	bool EnsureOverlayDirectory();
	bool EnsureRotationLibrary();
	bool EnsureProfilesDirectory();
	bool EnsureMessageFile(const QString &path, const QString &description) const;
	bool EnsureVariablesFile(const QString &path, const QString &description) const;
	QJsonObject CreateProfileDocument(const QString &name, bool migrateExisting) const;
	bool WriteProfileDocument(const QString &profileId, const QJsonObject &document);
	bool LoadContentProfile(const QString &profileId);
	void RefreshContentProfiles(const QString &selectProfile = QString());
	void RefreshVisualProfiles(const QString &selectProfile = QString());
	TempestVisualProfiles::Profile VisualProfile(const QString &id = QString()) const;
	void WatchContentProfileFiles();
	QString ProfileFilePath(const QString &profileId) const;
	QString ProfileMessagePath(const QString &profileId) const;
	QString ProfileVariablesPath(const QString &profileId) const;
	QStringList MessageLibraryRelativePaths(bool vaultElement) const;
	QStringList VariableLibraryRelativePaths(bool vaultElement) const;
	static QString ProfileIdForName(const QString &name);
	QStringList ReadRotationMessages(const QString &fallback = QString(), const QString &modeId = QString()) const;
	QJsonObject ReadMessageVariables() const;
	bool AppendRotationMessages(const QString &messages, const QString &playlist = QStringLiteral("common"));
	void RefreshMessagePlaylists(const QString &selectPlaylist = QString());
	void RefreshRotationLibrarySummary();
	void UpdateOverlayPath();
	QString BuildOverlayStateJson(const QString &modeId = QString(), bool vaultElement = false,
				      bool audioReactive = true, const QString &visualTheme = QString()) const;
	QString BuildOverlayHtml(const QString &modeId = QString(), bool audioReactive = true,
				 bool includeCountdown = true, const QString &visualTheme = QString()) const;
	QString BuildPortraitOverlayHtml(const QString &modeId = QString(), bool audioReactive = true,
					 bool includeCountdown = true, const QString &visualTheme = QString()) const;
	QString BuildVaultElementHtml(const QString &elementId, int width, int height, bool audioReactive = true,
				      const QString &visualTheme = QString()) const;
	bool RenderVaultElements();
	QString CurrentModeId() const;
	QString CurrentModeLabel() const;
	QString CurrentVisualTheme() const;
	QString CurrentSourceName() const;
	void RefreshExistingSource();
	void ApplySourceSettings(obs_source_t *source);
	bool CreateOrUpdateBrowserSource(const QString &sourceName, const QString &path, int width, int height,
					 bool centerInScene);
	QString StyledVariantPath(const QString &basePath, bool audioReactive) const;
	bool SelectedQuickAddIsReactive() const;
	void UpdateTextColorButton();
	void SetStatus(const QString &message, bool isError = false);

	QComboBox *contentProfile = nullptr;
	QComboBox *overlayMode = nullptr;
	QComboBox *overlayTheme = nullptr;
	QLineEdit *streamTitle = nullptr;
	QLineEdit *statusLine = nullptr;
	QFontComboBox *overlayFont = nullptr;
	QPushButton *textColorButton = nullptr;
	QPushButton *rotationLibraryButton = nullptr;
	QPushButton *composeMessageButton = nullptr;
	QPushButton *messageVariablesButton = nullptr;
	QComboBox *messageOrder = nullptr;
	QComboBox *messagePlaylist = nullptr;
	QSpinBox *rotationSeconds = nullptr;
	QSpinBox *countdownMinutes = nullptr;
	QLabel *countdownPreview = nullptr;
	QLabel *outputPathLabel = nullptr;
	QLabel *statusLabel = nullptr;
	QPushButton *startCountdownButton = nullptr;
	QPushButton *resetCountdownButton = nullptr;
	QPushButton *createSourceButton = nullptr;
	QComboBox *quickAddStyle = nullptr;
	QPushButton *createStartingScreenButton = nullptr;
	QPushButton *createCountdownTimerButton = nullptr;
	QPushButton *newProfileButton = nullptr;
	QPushButton *duplicateProfileButton = nullptr;
	QPushButton *openProfileFolderButton = nullptr;
	QPushButton *openVisualProfileFolderButton = nullptr;
	QFileSystemWatcher *rotationLibraryWatcher = nullptr;
	QTimer *renderDebounce = nullptr;
	QTimer *clockTimer = nullptr;

	QString overlayDirectory;
	QString overlayPath;
	QString profilesDirectory;
	QString globalRotationLibraryPath;
	QString globalMessageVariablesPath;
	QString rotationLibraryPath;
	QString messageVariablesPath;
	QString activeProfileId;
	QJsonObject activeProfileDocument;
	QVector<TempestVisualProfiles::Profile> visualProfiles;
	QString activeModeId;
	QString textColor = QStringLiteral("#BDF6FF");
	qint64 countdownEndMs = 0;
	bool countdownRunning = false;
	bool loadingProfile = false;
	quint64 renderRevision = 0;
};
