/**
 @file LogRegister.cpp
 @date 12.02.15
 @author Daniil A Megrabyan
 */

#include "LogRegister.hpp"

#include <QThread>
#include <QDateTime>
#include <QtCore/qdebug.h>
#include <QLoggingCategory>

#include <fcntl.h>
#include <unistd.h>

namespace Qaos {
	QtMessageHandler LogRegister::SystemMessageHandler = qInstallMessageHandler(&LogRegister::CustomMessageHandler);

	void LogRegister::CustomMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
	{
		GlobalInstance()->put(type, context, message);
	}

	void LogRegister::NullFile(int, QtMsgType, const QMessageLogContext&, const QString&)
	{

	}

	void LogRegister::TextFile(int file_descriptor, QtMsgType, const QMessageLogContext& context, const QString& message)
	{
		QByteArray line(message.toUtf8());
		if (context.function) {
			line.append(" in ").append(context.function);
		}
		if (context.file) {
			line.append(" at ").append(context.file).append(':').append(QByteArray::number(context.line));
		}
		line.append('\n');
		::write(file_descriptor, line.constData(), line.size());
	}

	void LogRegister::CSVFile(int file_descriptor, QtMsgType type, const QMessageLogContext& context, const QString& message)
	{
		const auto quote([](QByteArray field) -> QByteArray { return field.replace('"', "\"\"").prepend('"').append('"'); });

		QByteArray line(QByteArray::number(QDateTime::currentMSecsSinceEpoch()));
		line.append(';').append(QByteArray::number(reinterpret_cast<quintptr>(QThread::currentThreadId()), 16)).append(';');
		switch (type)
		{
			case QtDebugMsg:
				line.append('D');
				break;

			case QtInfoMsg:
				line.append('I');
				break;

			case QtWarningMsg:
				line.append('W');
				break;

			case QtCriticalMsg:
				line.append('C');
				break;

			case QtFatalMsg:
				line.append('F');
				break;
		}
		line.append(';').append(quote(context.function));
		line.append(';').append(quote(context.file)).append(';').append(QByteArray::number(context.line));
		line.append(';').append(quote(message.toUtf8())).append('\n');
		::write(file_descriptor, line.constData(), line.size());
	}

	LogRegister* LogRegister::GlobalInstance()
	{
		static LogRegister retval;
		return &retval;
	}

	LogRegister::LogRegister()
	:
		QObject(nullptr),

		_file_descriptor(-1),
		_file_function(&NullFile)
	{
	}

	LogRegister::~LogRegister()
	{
		/// @note Дескриптор не закрывается: потоки, пишущие при выходе, потеряли бы последние строки или попали бы в чужой файл с тем же номером
	}

	bool LogRegister::open(const QString& file_name, FileFormat file_format)
	{
		if (_file_descriptor >= 0) {
			return false;
		}
		switch (file_format) {
			case FileFormat::Text:
				_file_function = &TextFile;
				break;

			case FileFormat::CSV:
				_file_function = &CSVFile;
				break;

			default:
				_file_function = &NullFile;
				break;
		} if (FileFormat::None == file_format) {
			return true;
		}
		_file_name = file_name;
		return (_file_descriptor = ::open(QFile::encodeName(file_name).constData(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644)) >= 0;
	}

	bool LogRegister::close()
	{
		const int descriptor(_file_descriptor.exchange(-1));
		return descriptor >= 0 && 0 == ::close(descriptor);
	}

	void LogRegister::filter(QtMsgType type)
	{
		QLoggingCategory::defaultCategory()->setEnabled(QtMsgType::QtDebugMsg, (type <= QtMsgType::QtDebugMsg));
		QLoggingCategory::defaultCategory()->setEnabled(QtMsgType::QtInfoMsg, (type <= QtMsgType::QtInfoMsg));
		QLoggingCategory::defaultCategory()->setEnabled(QtMsgType::QtWarningMsg, (type <= QtMsgType::QtWarningMsg));
		QLoggingCategory::defaultCategory()->setEnabled(QtMsgType::QtCriticalMsg, (type <= QtMsgType::QtCriticalMsg));
		QLoggingCategory::defaultCategory()->setEnabled(QtMsgType::QtFatalMsg, (type <= QtMsgType::QtFatalMsg));
	}

	bool LogRegister::dump(QFile& file)
	{
		if (_file_descriptor < 0) {
			return false;
		} else if (file.fileName().isEmpty()) {
			::ftruncate(_file_descriptor, 0);
			return false;
		} else if (!file.isOpen()) {
			return false;
		}
		/// @note Копия, а не переименование: заменить файл под пишущими потоками нельзя. Строки, дописанные между копированием и усечением, теряются
		QFile log(_file_name);
		if (!log.open(QFile::ReadOnly)) {
			return false;
		}
		file.write(log.readAll());
		::ftruncate(_file_descriptor, 0);
		return file.seek(0);
	}

	void LogRegister::put(QtMsgType type, const QMessageLogContext& context, const QString& message)
	{
		if (SystemMessageHandler) {
			SystemMessageHandler(type, context, message);
		}

		_file_function.load(std::memory_order_relaxed)(_file_descriptor.load(std::memory_order_relaxed), type, context, message);

		/// @??? Qt::DirectConnection
		switch (type)
		{
			case QtDebugMsg:
//				fprintf(stdout, "[D] %s> %s (%s:%u)\n", function, message.toLocal8Bit().constData(), file, context.line);
//				fflush(stdout);
				emit debugMessaged(context.file, context.function, context.line, message);
				break;

			case QtInfoMsg:
//				fprintf(stdout, "[I] %s> %s (%s:%u)\n", function, message.toLocal8Bit().constData(), file, context.line);
//				fflush(stdout);
				emit infoMessaged(context.file, context.function, context.line, message);
				break;

			case QtWarningMsg:
//				fprintf(stdout, "[W] %s> %s (%s:%u)\n", function, message.toLocal8Bit().constData(), file, context.line);
//				fflush(stdout);
				emit warningMessaged(context.file, context.function, context.line, message);
				break;

			case QtCriticalMsg:
//				fprintf(stderr, "[C] %s> %s (%s:%u)\n", function, message.toLocal8Bit().constData(), file, context.line);
//				fflush(stderr);
				emit criticalMessaged(context.file, context.function, context.line, message);
				break;

			case QtFatalMsg:
//				fprintf(stderr, "[F] %s> %s (%s:%u)\n", function, message.toLocal8Bit().constData(), file, context.line);
//				fflush(stderr);
				emit fatalMessaged(context.file, context.function, context.line, message);
				break;
		}
	}
}
