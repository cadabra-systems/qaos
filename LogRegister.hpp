/**
 @file LogRegister.hpp
 @date 12.02.15
 @copyright Cadabra Systems / Abra
 @author Daniil A Megrabyan
*/

#ifndef Qaos_LogRegister_hpp
#define Qaos_LogRegister_hpp

#include <QObject>

#include <QFile>
#include <QMessageLogContext>
#include <QtGlobal>

#include <atomic>

namespace Qaos {
	/**
	 * @brief Журнал приложения: обработчик сообщений Qt пишет их в файл и раздаёт сигналами
	 * @note Пишут все потоки сразу: сообщение уходит одним write(2) в дескриптор с O_APPEND, ядро дописывает его целиком, и общего буфера у потоков нет
	 */
	class LogRegister : public QObject
	{
	/** @name Classes */
	/** @{ */
	public:
		enum class FileFormat
		{
			None = 0,
			Text = 'T',
			CSV = 'C'
		};
	/** @} */

	/** @name Qroperties */
	/** @{ */
	Q_OBJECT
	/** @} */

	/** @name Statics */
	/** @{ */
	public:
		static LogRegister* GlobalInstance();
	/** @} */

	/** @name Statics */
	/** @{ */
	private:
		static QtMessageHandler SystemMessageHandler;
		static void CustomMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message);
		static void NullFile(int file_descriptor, QtMsgType type, const QMessageLogContext& context, const QString& message);
		static void TextFile(int file_descriptor, QtMsgType type, const QMessageLogContext& context, const QString& message);
		static void CSVFile(int file_descriptor, QtMsgType type, const QMessageLogContext& context, const QString& message);
	/** @} */

	/** @name Constructors*/
	/** @{ */
	public:
		LogRegister();
		~LogRegister();
	/** @} */

	/** @name Properties */
	/** @{ */
	public:
		QString _file_name;
		std::atomic<int> _file_descriptor;
		std::atomic<void (*)(int, QtMsgType, const QMessageLogContext&, const QString&)> _file_function;
	/** @} */

	/** @name Procedures */
	/** @{ */
	public:
		bool open(const QString& file_name, FileFormat file_format = FileFormat::Text);
		bool close();
		void filter(QtMsgType type);
		bool dump(QFile& file);
		void put(QtMsgType type, const QMessageLogContext& context, const QString& message);
	/** @} */

	/** @name Setters */
	/** @{ */
	public:
	/** @} */

	/** @name Getters */
	/** @{ */
	public:
	/** @} */

	/** @name Hooks */
	/** @{ */
	public:
	/** @} */

	/** @name Signals */
	/** @{ */
	signals:
		void debugMessaged(QString file_name, QString function_name, int code_line, QString message);
		void infoMessaged(QString file_name, QString function_name, int code_line, QString message);
		void warningMessaged(QString file_name, QString function_name, int code_line, QString message);
		void criticalMessaged(QString file_name, QString function_name, int code_line, QString message);
		void fatalMessaged(QString file_name, QString function_name, int code_line, QString message);
	/** @} */

	/** @name Slots */
	/** @{ */
	private slots:
	/** @} */
	};
}

#endif
