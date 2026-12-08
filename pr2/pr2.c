#include <stdio.h>
#include <stdlib.h>
#include <regex.h>
#include <string.h>

int main(int argc, char *argv[])
{
	
	regex_t regex;
	int status;
	regmatch_t pmatch[1];


	char *text = argv[1];
	char *delim = "/";
	int pattern_start, pattern_end;
	char *pattern;
	if(text[0] == 's')
	{
		printf("Replace/Add\n");
		text = text + 2;
		pattern = strtok(text, delim);
		char *replace = strtok(NULL, delim);
		printf("%s, %s\n", pattern, replace);

		status = regcomp(&regex, pattern, REG_EXTENDED);
		status = regexec(&regex, argv[2], 0, pmatch, 0);
		
		if(status == 0)
		{
		printf("found\n");
		}

		regfree(&regex);

	}
	else if(text[0] == '/')
	{
		printf("Delete\n");
		text += 1;
		pattern = strtok(text,delim);
		printf("%s\n", pattern);

	}
	else
	{
		printf("Error");
		return 1;
	}
	
	return 0;
}
