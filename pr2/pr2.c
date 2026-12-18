#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <regex.h>
#include <string.h>
#include <unistd.h>
#include "method.h"

int main(int argc, char *argv[])
{
	// Если кол-во аргументов недостаточно, возвращает 1
	if (argc != 3)
	{
		fprintf(stderr, "Неверное кол-во аргументов\n");
		return 1;
	}

	// Открытие исходного файла для чтения
	FILE *in = fopen(argv[1], "r");
	if (in == NULL)
	{
		fprintf(stderr, "Ошибка открытия файла\n");
		return 1;
	}

	// Создаём временный файл для безопасной записи результата
	char tmp_name[1024];
	snprintf(tmp_name, sizeof(tmp_name), "%s.tmp", argv[1]);
	FILE *txt = fopen(tmp_name, "w");
	if (txt == NULL)
	{
		fprintf(stderr, "Ошибка создания временного файла\n");
		fclose(in);
		return 1;
	}

	// Динамический буфер и его вместимость для функции getline()
	char *buffer = NULL;
	size_t cap = 0;
	ssize_t nread;

	// Скомпилированное регулярное выражение и индексы начала и конца найденных совпадений
	regex_t regex;
	regmatch_t pmatch[1];

	// Команда, делитель и шаблон
	char *text = argv[2];
	char *delim = "/";
	char *pattern;

	// Если форма команды - удаление строки
	if (text[0] == '/' && strlen(text) >= 3 && text[strlen(text) - 2] == '/' && text[strlen(text) - 1] == 'd')
	{
		text += 1;

		// Извлечение шаблона и проверка на ошибку
		pattern = strtok(text, delim);
		if (pattern == NULL || regerr(&regex, pattern, txt) != 0)
		{
			fclose(in);
			remove(tmp_name);
			return 1;
		}

		// Построчное чтение файла
		while ((nread = getline(&buffer, &cap, in)) != -1)
		{
			// Убираем \n перед поиском
			int has_nl = 0;
			if (nread > 0 && buffer[nread - 1] == '\n')
			{
				has_nl = 1;
				buffer[nread - 1] = '\0';
			}
			
			// Пропуск пустых строк
			if(buffer[0] != '\0')
			{
				if(has_nl)
				{
					fputc('\n', txt);
				}
				continue;
			}

			// Вставляем лишь те строки, которые не совпали с выражением
			if (regexec(&regex, buffer, 0, NULL, 0) != 0)
			{
				fputs(buffer, txt);
				if (has_nl)
				{
					fputc('\n', txt);
				}
			}
		}

		regfree(&regex);
	}
	// Если форма команды - замена
	else if (text[0] == 's')
	{
		// Проверка на корректность команды
		int count = 0;
		for (char *p = text; (p = strchr(p, '/')) != NULL; p++)
		{
			count++;
		}
		if (count != 3 || text[1] != '/' || text[2] == '/')
		{
			fprintf(stderr, "Неверная форма команды\n");
			fclose(in);
			fclose(txt);
			remove(tmp_name);
			return 1;
		}
		// Сдвиг указателя на 2
		text += 2;

		// Извлечение шаблона и замены
		pattern = strtok(text, delim);
		char *replace = strtok(NULL, delim);

		// Проверка на правильность шаблона
		if (pattern == NULL || regerr(&regex, pattern, txt) != 0)
		{
			fclose(in);
			remove(tmp_name);
			return 1;
		}

		// Если замена пуста, срабатывает если между 2-ым и 3-им / ничего нет
		if (replace == NULL)
		{
			// Чтение строки через getline()
			while ((nread = getline(&buffer, &cap, in)) != -1)
			{
				int has_nl = 0;
				if (nread > 0 && buffer[nread - 1] == '\n')
				{
					has_nl = 1;
					buffer[nread - 1] = '\0';
				}
				
				// Пропуск пустых строк
				if(buffer[0] == '\0')
				{
					fputc('\n', txt);
					continue;
				}

				while (regexec(&regex, buffer, 1, pmatch, 0) == 0)
				{
					int start = pmatch[0].rm_so;
					int len = pmatch[0].rm_eo - start;
					// Если длина найденной подстроки равен нулю, то прерыв цикла
					if (len == 0)
					{
						break;
					}
					// Сдвиг хвоста строки влево поверх найденного, удаляя совпадение
					char *pos = buffer + start;
					memmove(pos, pos + len, strlen(pos + len) + 1);
				}
				// Вставляем новую строку и /n в файл txt
				fputs(buffer, txt);
				if (has_nl)
				{
					fputc('\n', txt);
				}
				
				
			}
			// Освобождаем скомпилированную стркоу
			regfree(&regex);
		}
		// Если замена - непустая
		else
		{
			// Длина замены, читаем строку и убираем \n, заменяя его на нулевой байт
			size_t rep_len = strlen(replace);

			while ((nread = getline(&buffer, &cap, in)) != -1)
			{
				int has_nl = 0;
				if (nread > 0 && buffer[nread - 1] == '\n')
				{
					has_nl = 1;
					buffer[nread - 1] = '\0';
				}

				if(buffer[0] == '\0')
				{
					fputc('\n', txt);
					continue;
				}
				// Индекс, с которого продолжается поиск совпадений
				int pos2 = 0;
				int flag = 0;
				// Поиск совпадений в непроверенном хвосте
				while (regexec(&regex, buffer + pos2, 1, pmatch, flag) == 0)
				{
					int start = pos2 + pmatch[0].rm_so;
					int olen = pmatch[0].rm_eo - pmatch[0].rm_so;

					// Проверяем, хватит ли места в buffer, если замена длиннее найденного фрагмента
					size_t cur_len = strlen(buffer);
					size_t needed = cur_len - olen + rep_len + 1;
					// Проверяем, влезает ли строка после замены в буфер cap. Увеличивает память в 2 раза, иначе удаляет временный файл и возвращает 1
					if (needed > cap)
					{
						size_t new_cap = needed * 2;
						char *tmp_buf = realloc(buffer, new_cap);
						if (tmp_buf == NULL)
						{
							fprintf(stderr, "Ошибка выделения памяти\n");
							free(buffer);
							regfree(&regex);
							fclose(in);
							fclose(txt);
							remove(tmp_name);
							return 1;
						}
						buffer = tmp_buf;
						cap = new_cap;
					}
					// Раздвигает/сжимает хвост строки и копирует на освободивщееся место замену
					char *pos = buffer + start;
					memmove(pos + rep_len, pos + olen, strlen(pos + olen) + 1);
					memcpy(pos, replace, rep_len);

					// Если шаблон ^ или $, прерывает цикл, чтобы не делать замену повторно
					if (strcmp(pattern, "^") == 0 || strcmp(pattern, "$") == 0)
					{
						break;
					}
					// Сдвиг индекса поиска за вставленную замену и ставил флаг REG_NOTBOL, если длина совпадения равна 0, то сдвигает еще на 1
					pos2 = start + (int)rep_len;
					flag = REG_NOTBOL;

					if (olen == 0)
					{
						if (buffer[pos2] == '\0')
						{
							break;
						}
						pos2++;
					}
				}
				
				// Запись строки в файл txt
				fputs(buffer, txt);
				if (has_nl)
				{
					fputc('\n', txt);	
				}
			}
			regfree(&regex);
		}
	}
	// Если команда не подошла ни под какой шаблон, то закрывает врееменный файл и возвращает 1
	else
	{
		fprintf(stderr, "Неверная форма команды\n");
		fclose(in);
		fclose(txt);
		remove(tmp_name);
		return 1;
	}

	// Освобождаем буфер, выделенный функцией getline()
	free(buffer);

	// Закрываем исходный и временный файлы и заменяем исходный файл результатом
	fclose(in);
	fclose(txt);
	rename(tmp_name, argv[1]);

	return 0;
}

