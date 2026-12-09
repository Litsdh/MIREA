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
	if(text[0] == 's')
	{
		text += 2;
		char *pattern = strtok(text, delim);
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
	else if(text[0] == '/')
	{
		printf("Delete\n");
		text += 1;
		pattern = strtok(text,delim);
		printf("%s\n", pattern);

		status = regcomp(&regex, pattern, REG_EXTENDED);
		status = regexec(&regex, buffer, 1, pmatch,0);
		if(status == 0)
		{
			while(status==0)
			{
				printf("found\n pos start %d\n pos end %d\n", pmatch[0].rm_so, pmatch[0].rm_eo);
				printf("%s\n", argv[2]);
				int start = pmatch[0].rm_so;
				int len = pmatch[0].rm_eo - pmatch[0].rm_so;
				char *pos = argv[2]+start;
				memmove(pos, pos+len, strlen(pos+len)+1);
				printf("%s\n", argv[2]);
				status = regexec(&regex, argv[2], 1, pmatch,0);
			}
		}

	}
	else
	{
		printf("Error");
		return 1;
	}
	
	return 0;
}
