#include <stdio.h>
#include <stdlib.h>
#include <regex.h>
#include <string.h>

int main(int argc, char *argv[])
{
	FILE *txt = fopen("text.txt", "r");
	FILE *temp = fopen("temp.txt", "w");
	
	char buffer[4096];



	regex_t regex;
	int status;
	regmatch_t pmatch[1];


	char *text = argv[1];
	char *delim = "/";
	char *pattern;
	printf("%d", text[strlen(text)-1] == '/' && text[strlen(text)-2] == '/');
	
	if(text[0] == '/' || text[strlen(text)-1] == '/' && text[strlen(text)-2] == '/')
	{
		printf("Delete\n");
		text += 1;
		pattern = strtok(text, delim);
		printf("%s\n", pattern);
		regcomp(&regex, pattern, REG_EXTENDED);
		while(fgets(buffer, sizeof(buffer), txt) != NULL)
		{
			while(regexec(&regex, buffer, 1, pmatch, 0) == 0)
			{
				printf("Done\n");
				int start = pmatch[0].rm_so;
				int len = pmatch[0].rm_eo - start;
				char *pos = buffer + start;
				memmove(pos,pos+len,strlen(pos+len) + 1);
			}
			fputs(buffer,temp);

		}
	}
	else if(text[0] == 's')
	{
		text += 2;
		pattern = strtok(text, delim);
		char *replace = strtok(NULL, delim);
		printf("%s  --  %s\n", pattern, replace);
		regcomp(&regex, pattern, REG_EXTENDED);

		while(fgets(buffer,sizeof(buffer),txt) != NULL)
		{
			int pos2 = 0;
			int flag = 0;
			while(regexec(&regex, buffer + pos2, 1, pmatch, flag) == 0)
			{
				printf("Done\n");
				int start = pos2 + pmatch[0].rm_so;
				int olen = pmatch[0].rm_eo - pmatch[0].rm_so;
				int len = strlen(replace);
				char *pos = buffer + start;

				memmove(pos+len, pos+olen,strlen(pos+olen)+1);
				memcpy(pos,replace,len);
				if(strcmp(pattern, "^") == 0)
				{
					break;
				}
				pos2 = start + len;
				flag = REG_NOTBOL;
			}
			fputs(buffer, temp);
		}
		regfree(&regex);

	}
	else
	{
		printf("Error");
		return 1;
	}
	
	return 0;
}
