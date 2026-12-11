#include <stdio.h>
#include <stdlib.h>
#include <regex.h>
#include <string.h>
#include <unistd.h>
#include "method.h"

int main(int argc, char *argv[])
{
	// Если кол-во агрументов недостаточно, возвращает 1
	if(argc != 3)
	{
		printf("Неверное кол-во аргументов\n");
		return 1;
	}
	
	// Открытие файла text.txt
	FILE *txt = fopen(argv[1], "r+");
	
	// Проверка открытия файла
	if(txt == NULL)
	{
		printf("Ошибка открытия файла\n");
		return 1;
	}
	
	fseek(txt,0,SEEK_END);
	long size = ftell(txt);
	rewind(txt);
	
	char *con = malloc(size+1);
	int read = fread(con, 1, size, txt);
	con[read] = '\0';
	
	rewind(txt);
	
	char *c = con;

	// Создание переменной для строки
	char buffer[4096];
	
	// Скомпилированное регулярное выражение и индексы начала и конца найденных совпадений
	regex_t regex;
	regmatch_t pmatch[1];

	// Команда, делитель и шаблон
	char *text = argv[2];
	char *delim = "/";
	char *pattern;

	// Если форма команды - удаление строки
	if(text[0] == '/' && text[strlen(text)-2] == '/' && text[strlen(text)-1] == 'd')
	{
		text += 1;
		
		//Извлечение шаблона и проверка на ошибку
		pattern = strtok(text, delim);
		// Проверка на ошибку регулярного выражения
		regerr(&regex, pattern, txt);
		while(*c != '\0')
		{
			// Указатель на перенос строки	
			char *nl = strchr(c,'\n');
			// Длина строки, если переноса нет, то вычитаем длину от указателя до конца файла
			int len;
			if(nl != NULL)
			{
				len = nl - c + 1;
			}
			else
			{
				len = strlen(c);
			}
			// Копируем строку в buffer, сдвиг на следующую строку
			memcpy(buffer, c, len);
			buffer[len] = '\0';
			c += len;
			
			// Вставляем лишь те строки, которые не совпали с выражением
			if(regexec(&regex, buffer, 0, NULL, 0) != 0)
			{
				fputs(buffer, txt);
			}

			
		}
		// Освобождение памяти под регулярное выражение
		regfree(&regex);
	}

	// Если форма команды - замена подстроки
	else if(text[0] == 's')
	{

		// Проверка на корректность команды
		int count = 0;
		for(char *p = text; (p = strchr(p, '/')) != NULL; p++)
		{
			count ++;
		}
		if(count != 3)
		{
			printf("Неверная форма команды\n");
			free(con);
			fclose(txt);
			return 1;
		}

		text += 2;

		// Извлечение шаблона и замены
		pattern = strtok(text, delim);
		char *replace = strtok(NULL, delim);
		
		// Проверка на правильность шаблона
		regerr(&regex, pattern, txt);
		
		// Если замена пуста
		if(replace == NULL)
		{	// Если строка существует
			while(*c != '\0')
			{
				char *nl = strchr(c, '\n');
				int len;
				if(nl != NULL)
				{
					len = nl - c + 1;
				}
				else
				{
					len = strlen(c);
				}
				memcpy(buffer, c, len);
				buffer[len] = '\0';
				c+=len;
				
				// Если есть совпадение с шаблоном
				while(regexec(&regex, buffer,1,pmatch,0) == 0)
				{
					// Начало и конец совпадения
					int start = pmatch[0].rm_so;
					int len = pmatch[0].rm_eo - start;
					// Указатель на первый символ совпадения
					char *pos = buffer + start;
					// Сдвиг хвоста строки к его началу (удаление подстроки)
					memmove(pos,pos+len,strlen(pos+len)+1);
				}
			// Вставка строки в файл
			fputs(buffer,txt);
			}
			// Освобождение памяти под рег. выражение
			regfree(&regex);
		}		
		else
		{
			while(*c != '\0')
			{
				char *nl = strchr(c, '\n');
				int len;
				if(nl != NULL)
				{
					len = nl - c + 1;
				}
				else
				{
					len = strlen(c);
				}
				memcpy(buffer, c, len);
				buffer[len] = '\0';
				c += len;

				// Индекс, с которого нужно продолжить поиск шаблона и флаг поиска
				int pos2 = 0;
				int flag = 0;
				while(regexec(&regex, buffer + pos2, 1, pmatch, flag) == 0)
				{
					// Индекс начала, длина шаблона и длина замены
					int start = pos2 + pmatch[0].rm_so;
					int olen = pmatch[0].rm_eo - pmatch[0].rm_so;
					int len = strlen(replace);

					char *pos = buffer + start;
					// Освобождение или сжимание места для новой подстроки
					memmove(pos+len, pos+olen,strlen(pos+olen)+1);
					// Вставка замены 
					memcpy(pos,replace,len);
					// Защита от повторения начала и конца
					if(strcmp(pattern, "^") == 0 || strcmp(pattern, "$") == 0)
					{
						break;
					}
					// Сдвиг позиции с учетом новой длины
					pos2 = start + len;
					// Ставим флаг REG_NOTBOL для предотвращения срабатывания якоря ^
					flag = REG_NOTBOL;
				}
				// Вставка новой строки в файл
				fputs(buffer, txt);
			}
			// Освобождение памяти под рег. выражение
			regfree(&regex);
		}

	}
	// Если форма команды неверна: возвращает 1
	else
	{
		printf("Неверная форма команды\n");
		free(con);
		fclose(txt);
		return 1;
	}
	// Сброс буфера памяти
	fflush(txt);
	// Новая длина файла
	long nsize = ftell(txt);
	// Обрезка хвоста
	ftruncate(fileno(txt), nsize);
	//Освобождение памяти
	free(con);
	// Закрытие файла
	fclose(txt);
	

	return 0;
}
