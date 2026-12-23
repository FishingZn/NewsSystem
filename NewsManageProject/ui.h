#ifndef UI_H
#define UI_H

#include "model.h"
#include "error.h"

int uiRun(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead);

#endif