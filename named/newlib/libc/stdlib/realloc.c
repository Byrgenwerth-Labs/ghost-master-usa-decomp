#ifdef MALLOC_PROVIDED
int _dummy_calloc = 1;
#else
/* realloc.c -- a wrapper for realloc_r.  */

#include <_ansi.h>
#include <reent.h>
#include <stdlib.h>
#include <malloc.h>

#ifndef _REENT_ONLY

_PTR
_DEFUN (realloc, (ap, nbytes),
	_PTR ap _AND
	size_t nbytes)
{
  /* changed for this game: lock around the reentrant heap call.  */
  _PTR result;
  __malloc_lock (_REENT);
  result = _realloc_r (_REENT, ap, nbytes);
  __malloc_unlock (_REENT);
  return result;
}

#endif
#endif /* MALLOC_PROVIDED */
