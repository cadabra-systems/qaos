#include "MIMEDatabase.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QQmlEngine>
#include <QXmlStreamReader>

namespace Qaos {
	QList<MIMEDatabase::Glob> MIMEDatabase::GlobList()
	{
		const QRegularExpression scheme_expression(R"(^[A-Za-z][A-Za-z0-9+.\-*?]*:)");
		QList<Glob> retval;
		const QDir directory(":/qt-project.org/qmime/packages"); /// @
		for (const QString& file_name : directory.entryList(QDir::Files)) {
			QFile file(directory.filePath(file_name));
			if (!file.open(QIODevice::ReadOnly)) {
				continue;
			}
			QString name;
			QXmlStreamReader reader(&file);
			while (!reader.atEnd()) {
				if (QXmlStreamReader::StartElement != reader.readNext()) {
					continue;
				} else if (reader.name() == u"mime-type") {
					name = reader.attributes().value("type").toString();
				} else if (reader.name() == u"glob" && !name.isEmpty()) {
					const QString pattern(reader.attributes().value("pattern").toString());
					if (scheme_expression.match(pattern).hasMatch()) {
						retval.append
						(
							{
								QRegularExpression
								(
									QRegularExpression::wildcardToRegularExpression(pattern, QRegularExpression::NonPathWildcardConversion),
									reader.attributes().value("case-sensitive") == u"true" ? QRegularExpression::NoPatternOption : QRegularExpression::CaseInsensitiveOption
								),
								name,
								reader.attributes().hasAttribute("weight") ? reader.attributes().value("weight").toInt() : 50,
								pattern.size()
							}
						);
					}
				}
			}
		}
		return retval;
	}

	MIMEDatabase* MIMEDatabase::GlobalInstance()
	{
		static MIMEDatabase retval;
		return &retval;
	}

	MIMEDatabase* MIMEDatabase::create(QQmlEngine* engine, QJSEngine* script_engine)
	{
		MIMEDatabase* retval(MIMEDatabase::GlobalInstance());
		QQmlEngine::setObjectOwnership(retval, QQmlEngine::CppOwnership);
		return retval;
	}

	MIMEDatabase::MIMEDatabase(QObject* parent)
	:
		QObject(parent)
	{

	}

	const QList<MIMEDatabase::Glob>& MIMEDatabase::getGlobList() const
	{
		static const QList<MIMEDatabase::Glob> retval(MIMEDatabase::GlobList());
		return retval;
	}

	QMimeType MIMEDatabase::getType(const QUrl& url) const
	{
		if (url.isLocalFile()) {
			return _database.mimeTypeForFile(url.toLocalFile());
		}
		const QString address(url.toString(QUrl::RemoveQuery | QUrl::RemoveFragment));
		const Glob* match(nullptr);
		for (const Glob& glob : getGlobList()) {
			if (
				glob.expression.match(address).hasMatch()
				&&
				(!match || glob.weight > match->weight || (glob.weight == match->weight && glob.length > match->length))
			) {
				match = &glob;
			}
		}
		if (match) {
			const QMimeType retval(_database.mimeTypeForName(match->name));
			if (retval.isValid()) {
				return retval;
			}
		}
		const QString scheme(url.scheme());
		if (scheme.startsWith("http") || scheme == "mailto") {
			return _database.mimeTypeForUrl(url);
		}
		/// @note Прочие схемы - по расширению пути; не узнали - схема ни наша, ни стандартная: типа нет
		const QMimeType retval(_database.mimeTypeForFile(url.path(), QMimeDatabase::MatchExtension));
		return retval.isDefault() ? QMimeType() : retval;
	}

	QMimeType MIMEDatabase::getType(const QString& name) const
	{
		return _database.mimeTypeForName(name);
	}

	QMimeType MIMEDatabase::getType(const QFileInfo& file_info, QMimeDatabase::MatchMode match_mode) const
	{
		return _database.mimeTypeForFile(file_info, match_mode);
	}
}
