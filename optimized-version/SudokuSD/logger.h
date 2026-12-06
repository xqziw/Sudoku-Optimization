#ifndef LOGGER_H
#define LOGGER_H

int logger_init(void);

void logger_shutdown(void);

void log_msg(const char *category, const char *fmt, ...);

#endif /* LOGGER_H */
