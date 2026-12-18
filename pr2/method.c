#include <stdio.h>
#include <regex.h>
#include "method.h"

int regerr(regex_t *regex, char *pattern, FILE *txt)
{

	// Статус компилирования регулярного выражения
	int status = regcomp(regex, pattern, REG_EXTENDED | REG_NEWLINE);
	// Если статус равен не 0, то закрытие текстового файла, вывод ошибки и возвращает 1
	if(status != 0)
	{
		char errbuf[256];
		regerror(status, regex, errbuf, sizeof(errbuf));
		fprintf(stderr, "Неправильный шаблон: %s\n", errbuf);
		fclose(txt);
		return 1;
	}
	else
	{
		return 0;
	}

}
