#ifndef Qaos_MIMEDatabase_hpp
#define Qaos_MIMEDatabase_hpp

#include <QUrl>
#include <QList>
#include <QObject>
#include <QString>
#include <QMimeType>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

namespace Qaos {
	/**
	 * @brief Надстройка над QMimeDatabase, которая узнаёт тип и по адресу целиком: glob, начатый схемой (cube:, kinescope:, http?:),
	 * из тех же XML-пакетов в :/qt-project.org/qmime/packages, что читает сам QMimeDatabase (Qt 6.8+)
	 * @note QMimeDatabase сравнивает glob только с именем файла, схема и путь к тому времени срезаны: шаблон со схемой ему
	 * не виден и не мешает. MIMEDatabase сравнивает такой шаблон с адресом без query и fragment; '*' захватывает и '/'.
	 * @note Шаблоны со схемой проверяются раньше http(s): так хост узнаётся по адресу (https://youtu.be/...); не подошло -
	 * как у QMimeDatabase::mimeTypeForUrl, только прочая схема, не узнанная и по расширению, получает не octet-stream, а
	 * недействительный тип: её нет ни в пакетах, ни среди стандартных (их объявляет свой пакет Qaos, MIME.xml: x-scheme-handler/mailto).
	 * @note Из подошедших побеждает больший weight (по умолчанию 50), при равном - более длинный шаблон.
	 * @note Пакеты в ресурсах неизменны: они читаются один раз, при первом обращении.
	 * @note В QML - синглтон MIMEDatabase: getType(url).name, getType(name).inherits(...).
	 */
	class MIMEDatabase : public QObject
	{
	/** @name Classes */
	/** @{ */
	private:
		struct Glob
		{
			QRegularExpression expression;
			QString name;
			int weight;
			qsizetype length;
		};
	/** @} */

	/** @name Statics */
	/** @{ */
	public:
		static QList<Glob> GlobList();

		static MIMEDatabase* GlobalInstance();
		static MIMEDatabase* create(QQmlEngine* engine, QJSEngine* script_engine);
	/** @} */

	/** @name Qroperties */
	/** @{ */
	Q_OBJECT
		QML_NAMED_ELEMENT(MIMEDatabase)
		QML_SINGLETON
	/** @} */

	/** @name Constructors */
	/** @{ */
	private:
		MIMEDatabase(QObject* parent = nullptr);
		virtual ~MIMEDatabase() override = default;
	/** @} */

	/** @name Properties */
	/** @{ */
	private:
		QMimeDatabase _database;
	/** @} */

	/** @name Getters */
	/** @{ */
	public:
		const QList<Glob>& getGlobList() const;

		Q_INVOKABLE QMimeType getType(const QUrl& url) const;
		Q_INVOKABLE QMimeType getType(const QString& name) const;
		Q_INVOKABLE QMimeType getType(const QFileInfo& file_info, QMimeDatabase::MatchMode match_mode = QMimeDatabase::MatchDefault) const;
	/** @} */
	};
}

#endif
