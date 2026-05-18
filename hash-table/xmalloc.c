#include "xmalloc.h"

#include <stdio.h>
#include <stdlib.h>

void *xmalloc(size_t size)
{
	void *ptr = malloc(size);

	if (ptr == NULL)
	{
		fprintf(stderr, "xmalloc: out of memory\n");
		exit(EXIT_FAILURE);
	}

	return ptr;
}

void *xcalloc(size_t nmemb, size_t size)
{
	void *ptr = calloc(nmemb, size);

	if (ptr == NULL)
	{
		fprintf(stderr, "xcalloc: out of memory\n");
		exit(EXIT_FAILURE);
	}

	return ptr;
}
