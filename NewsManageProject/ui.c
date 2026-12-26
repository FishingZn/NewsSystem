#define _CRT_SECURE_NO_WARNINGS
#include "fileio.h"
#include "model.h"
#include "error.h"
#include "ui.h"
#include "util.h"
#include "auth.h"
#include "news.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <windows.h>
#include <limits.h>

#define TRUE 1
#define FAIL 0

static void clearScreen(void);//清理屏幕
static void pressToContinue(void);//按键以继续
static void waitTwoSeconds(void);//等两秒
static void dividing_line(void);//分割线
static int requireLogin(UserNode* currentUser);//需要用户权限
static int requireAdmin(UserNode* currentUser);//需要管理员权限
static int countNews(NewsNode* newshead);//计数通过审核的新闻数量
static NewsNode* nextPassedNews(NewsNode* p);//跳过没通过的新闻
static int readInput(char* buf, int size);//处理所有输入时非用户输入问题
static int loginMenu(UserNode** userHead, UserNode** currentUser);
static int registerMenu(UserNode** userHead, UserNode** currentUser);
static int newsMenu(UserNode** userHead,NewsNode** newsHead, CommentNode** commentHead,UserNode** currentUser,int newsId);
static int commentMenu(NewsNode** newsHead,CommentNode** commentHead,UserNode** currentUser);
static int filterMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int searchMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int mymenuMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int newsPublishMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int newsManagementMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int statisticsMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,UserNode** currentUser);
static int administratorNewsManagementMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int reviewMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int userManagementMenu(UserNode** userHead,UserNode** currentUser);
static int settingMenu(UserNode** userHead);
static void showStartupScreen(void);
static void showExitScreen(void);
static int countReviewNews(NewsNode* newshead);
static NewsNode* nextReviewNews(NewsNode* p);
const char* categoryText(Category c);
static int reviewUi(NewsNode** newsHead, UserNode** currentUser, NewsNode* target);
static NewsNode* findReviewNewsByIndex(NewsNode* head, int targetIndex);
static NewsNode* findPassNewsByIndex(NewsNode* head, int targetIndex);
static NewsNode* findNewsById(NewsNode* head, int id);
static int changeUi(NewsNode** newsHead,UserNode** currentUser, NewsNode** deletedHead,NewsNode* target);

//启动ui程序，进入主界面
int uiRun(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead) {
    showStartupScreen();//启动画面
    int running = 1;//循环开关
    char command[32];//用户输入的指令
    int mainPage = 1;//页数从0开始
    UserNode* currentUser = NULL;   /* NULL 表示访客 */
    while (running) {//主界面
        clearScreen();
        printf("--------------Main Menu-------------\n\n");
        dividing_line();
        int pageMax = 0;
        //显示新闻列表
        int totalNews = countNews(*newsHead);
        if (totalNews == 0) {                                                               //无新闻时显示的界面
            printf("暂无新闻\n\n");

        } else {                                                                            //有新闻时显示的页面
            pageMax = (totalNews % 10 == 0) ? (totalNews / 10) : (totalNews / 10 + 1);//计算最大页数
            if (pageMax == 0) {//如果当前页数越界重新定页数
                mainPage = 1;
            } else if (mainPage > pageMax) {
                mainPage = pageMax;
            }

            NewsNode* p = nextPassedNews(*newsHead);

            for (int i = 0; i < (mainPage - 1) * 10 && p != NULL; i++) {//打印本页面的新闻
                p = nextPassedNews(p->next);
            }

            for (int i = 1; i <= 10 && p != NULL; i++) {
                printf("%d | %s | %s\n", i, p->title, p->publishTime);
                p = nextPassedNews(p->next);
            }
        }
        dividing_line();

        printf("You can:\n1，输入“quit”退出系统。\n"
        );
        if (totalNews != 0) {
            printf("2，输入“news_x”（阿拉伯数字）进入第x个新闻。\n"
                "3，输入“filter”进入排序。\n"
                "4，输入“search”进入搜索。\n"
                "5，输入“uppage/downpage”切换至新闻列表的上一页/下一页。\n");
        }

        dividing_line();

        if (currentUser == NULL) {//登录状态
            printf("                          您是：访客\n");
            printf("  请输入“login”登录。\n");
            printf("提示：未登录将只能进行翻页和查看新闻操作，无法进行检索，搜索，进入个人菜单，发表评论等操作。\n");
            dividing_line();
            printf("\n");
        } else {
            printf("      当前用户：%s | 身份：%s\n\n",currentUser->name, currentUser->role == ROLE_ADMIN ? "管理员" : "普通用户");
            printf("  请输入“mymenu”进入个人菜单。\n");
            dividing_line();
            printf("\n");
        }
        
        printf("请输入：");

        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            showExitScreen();//退出画面
            running = 0;

            //登录
        } else if (strcmp(command, "login") == 0) {
            if (currentUser != NULL) {
                printf("已登录。\n");
                waitTwoSeconds();
            } else {
                int result = loginMenu(userHead, &currentUser); //调用登录界面
                if (result != ERR_OK) {
                    printf("打开登录界面失败，错误码：%d\n", result);
                    waitTwoSeconds();
                }
            }

            //检索
        } else if (strcmp(command, "filter") == 0) {
            if (totalNews == 0) {
                printf("指令无效，无新闻可排序。\n");
                waitTwoSeconds();
            }else{
                if (currentUser == NULL) {//检查是否登录
                    printf("请先登录。\n");
                    waitTwoSeconds();
                    int result = loginMenu(userHead, &currentUser);//调用登录界面
                    if (result != ERR_OK) {
                        printf("打开登录界面失败，错误码：%d\n", result);
                        waitTwoSeconds();
                    }
                } else {
                    int result = filterMenu(userHead, newsHead, deletedHead, commentHead, &currentUser);//调用检索界面
                    if (result != ERR_OK) {
                        printf("打开排序界面失败，错误码：%d\n", result);
                        waitTwoSeconds();
                    }
                }
            }

            //搜索
        } else if (strcmp(command, "search") == 0) {
            if (totalNews == 0) {
                printf("指令无效，无新闻可检索。\n");
                waitTwoSeconds();
            } else {
                if (currentUser == NULL) {//检查是否登录
                    printf("请先登录。\n");
                    waitTwoSeconds();
                    int result = loginMenu(userHead, &currentUser);//调用登录
                    if (result != ERR_OK) {
                        printf("打开登录界面失败，错误码：%d\n", result);
                        waitTwoSeconds();
                    }
                } else {
                    int result = searchMenu(userHead, newsHead, deletedHead, commentHead, &currentUser); //调用搜索界面
                    if (result != ERR_OK) {
                        printf("打开搜索界面失败，错误码：%d\n", result);
                        waitTwoSeconds();
                    }
                }
            }

            //上一页
        } else if (strcmp(command, "uppage") == 0) {
            if (totalNews == 0) {
                printf("指令无效，不可翻页。\n");
                waitTwoSeconds();
            } else {
                if (mainPage > 1) {
                    mainPage--;
                } else {
                    printf("已经是第一页，不能翻至上一页。");
                    waitTwoSeconds();
                }
            }

            //下一页
        } else if (strcmp(command, "downpage") == 0) {
            if (totalNews == 0) {
                printf("指令无效，不可翻页。\n");
                waitTwoSeconds();
            } else {
                if (mainPage < pageMax) {
                    mainPage++;
                } else {
                    printf("已经是最后一页，不能翻至下一页。");
                    waitTwoSeconds();
                }
            }

            //个人界面
        } else if (strcmp(command, "mymenu") == 0) {
            if (currentUser == NULL) {
                printf("请先登录。\n");
                waitTwoSeconds();
                int result = loginMenu(userHead, &currentUser);
                if (result != ERR_OK) {
                    printf("打开登录界面失败，错误码：%d\n", result);
                    waitTwoSeconds();
                }
            } else {
                int result = mymenuMenu(userHead, newsHead, deletedHead, commentHead, &currentUser);//调用个人界面
                if (result != ERR_OK) {
                    printf("打开个人界面失败，错误码：%d\n", result);
                    waitTwoSeconds();
                }
            }

            //新闻界面
        } else if (strncmp(command, "news_", 5) == 0) {
            if (totalNews == 0) {
                printf("指令无效，无新闻可检索。\n");
                waitTwoSeconds();
            } else {
                int index = 0;
                int result = parseIndex(command, &index);//检验命令
                if (result != ERR_OK) {
                    printf("输入格式错误，错误码：%d。\n", result);
                    waitTwoSeconds();
                    continue;
                } else {
                    int targetIndex = (mainPage - 1) * 10 + index;
                    NewsNode* target = findPassNewsByIndex(*newsHead, targetIndex);//查找实际id
                    if (target == NULL) {
                        printf("该序号没有已通过新闻。\n");
                        waitTwoSeconds();
                        continue;
                    }

                    int result = newsMenu(userHead, newsHead, commentHead, &currentUser, target->id);//按编号打开，调用新闻详情
                    if (result != ERR_OK) {
                        printf("打开新闻失败，错误码：%d\n", result);
                        waitTwoSeconds();
                    }
                }
            }
        } else if (strcmp(command, "123123") == 0) {//后门，记得做完后删
            UserNode* p = *userHead;
            while (p->role != ROLE_ADMIN) {
                p = p->next;
            }
            currentUser = p;
        }else {
                printf("输入无效，请重新输入。");//用户无效命令
                waitTwoSeconds();
        }
    }
    return ERR_OK;
}



//登录界面
static int loginMenu(UserNode** userHead,
    UserNode** currentUser) {
    int running = 1;
    char email[EMAIL_LEN];
    char password[PASSWORD_LEN];
    while (running) {
        clearScreen();
        printf("--------------Login Menu-------------\n\n");
        printf("#你好，会员！ 或者…………成为会员？#\n\n");
        printf("请输入您的邮箱。\n    （或者您想要注册？请输入“register”!）\n输入“quit”以返回主菜单\n");
        dividing_line();
        printf("请输入：");
        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
        return ERR_OK;
        } else if (strcmp(command, "register") == 0) {

            //调用注册界面
            int result = registerMenu(userHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打开注册界面失败，错误码：%d\n", result);
                waitTwoSeconds();
            } else {
                return ERR_OK;
            }
        } else {       
            strcpy(email, command);
            int result = isValidEmail(email);//邮箱检验
            if (result == ERR_INVALID_INPUT) {
                printf("\n输入邮件格式有误。\n");
                pressToContinue();
            } else {
                printf("\n请输入密码：");
                if (readInput(password, sizeof(password)) != ERR_OK) return ERR_INPUT;//读取用户输入出错
                int result = isValidPassword(password);//检验密码
                if (result != ERR_OK) {
                    printf("\n输入错误，错误码：%d\n", result);
                    waitTwoSeconds();
                } else {

                    //调用登录
                    int result = authLogin(*userHead, currentUser, email, password);
                    if (result == ERR_OK) {
                        UserNode* user = *currentUser;
                        printf("\n登录成功！欢迎欢迎，热烈欢迎！！！\n");
                        if (user->role == ROLE_ADMIN) {
                            printf("身份：管理员。\n");
                        } else {
                            printf("身份：普通用户。\n");
                        }
                        pressToContinue();
                        return ERR_OK;
                    } else if (result == ERR_WRONG_PASSWORD || result == ERR_NOT_FOUND) {
                        printf("\n邮箱或密码错误，请重新输入。\n");
                        pressToContinue();
                    } else {
                        printf("\n登录失败，错误码：%d\n", result);
                        pressToContinue();
                    }
                }
            }
        }
        
    }
    return ERR_OK;
}

//注册界面
static int registerMenu(UserNode** userHead,UserNode** currentUser) {
    clearScreen();
    printf("------------Register Menu-----------\n\n");
    int runningOut = 1;
    char email[EMAIL_LEN];
    char name[NAME_LEN];
    char password[PASSWORD_LEN];
    char confirm[PASSWORD_LEN];
    while (runningOut) {
        printf("欢迎注册！请依次输入您的：邮箱、用户名、密码。\n     输入“quit”以退出。\n\n");
        dividing_line();
        printf("您的邮箱是：");
        int running = 1;
        while (running) {//循环输入邮箱
            if (readInput(email, sizeof(email)) != ERR_OK) return ERR_INPUT;//读取用户输入出错
            if (strcmp(email, "quit") == 0 || strcmp(email, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            }
            if (isValidEmail(email) != ERR_OK) {//验证邮箱格式
                printf("\n邮件格式有误。\n请再次输入邮箱：");
                continue;
            } else {
                running = 0;
            }
        }
        printf("\n请输入名称：");
        running = 1;
        while (running) {//循环输入名字
            if (readInput(name, sizeof(name)) != ERR_OK) return ERR_INPUT;
            if (strcmp(name, "quit") == 0 || strcmp(name, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            }
            if (isValidName(name) != ERR_OK) {//验证名称
                printf("\n名称格式有误。\n请再次输入名称：");
                continue;
            } else {
                running = 0;
            }
        }
        printf("\n请输入密码：");
        running = 1;
        while (running) {//循环输入密码
            if (readInput(password, sizeof(password)) != ERR_OK) return ERR_INPUT;
            if (strcmp(password, "quit") == 0 || strcmp(password, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            }
            if (isValidPassword(password) != ERR_OK) {//验证密码
                printf("\n密码格式有误。\n请再次输入密码：");
                continue;
            }else {
                printf("\n请再次输入密码：");
                if (readInput(confirm, sizeof(confirm)) != ERR_OK) return ERR_INPUT;//二次验证
                if (isValidPassword(confirm) != ERR_OK) {
                    printf("\n密码格式有误。\n请再次输入密码：");
                    continue;
                } else {
                    if (strcmp(password, confirm) == 0) {

                        //调用注册
                        int result = authRegister(userHead, currentUser, email, name, password);
                        if (result != ERR_OK) {
                            printf("\n注册失败，错误码：%d\n", result);
                            waitTwoSeconds();
                            running = 0;
                        } else {
                            printf("\n恭喜，注册成功!");
                            pressToContinue();
                            return ERR_OK;
                        }
                    } else {
                        printf("\n两次输入密码不符，请重新输入:");
                    }
                }
            }
        }
    }
    return ERR_OK;
}



//新闻界面
static int newsMenu(UserNode** userHead,
    NewsNode** newsHead,
    CommentNode** commentHead,
    UserNode** currentUser,
    int newsId){//打开的新闻在全部新闻中通过审核的编码
        
    int running = 1;

    while(running){
        clearScreen();
         printf("--------------News Menu-------------\n\n");
         NewsNode* p = findNewsById(*newsHead, newsId);
         if (p == NULL)return ERR_NOT_FOUND;
         printf("%s\n",p->title);
         dividing_line();
         printf("\n%s\n\n", p->content);
        dividing_line();
        printf("1，输入“quit”退出。\n2,输入“comment”发表评论。\n");
        printf("评论未设计\n");
        //《=================================================调用打印评论函数
        dividing_line();
        printf("请输入：");
        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
        return ERR_OK;
        }else if(strcmp(command, "comment") == 0){
            int result =  commentMenu(newsHead, commentHead,currentUser);
            if (result != ERR_OK) {
                printf("打开发布评论界面失败，错误码：%d\n", result);
                waitTwoSeconds();
            }
        }else{
            printf("指令错误。\n");
            waitTwoSeconds();
        }
    }
    return ERR_OK;
}

//发布评论界面
static int commentMenu(
    NewsNode** newsHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
        
    int running = 1;

    while(running){
        clearScreen();
        printf("------------Comment Menu------------\n");
        printf("请输入您的评论。\n输入“quit”以退出。\n\n");
        dividing_line();
        printf("请输入：");
        char comment[COMMENT_LEN];
        if (readInput(comment, sizeof(comment)) != ERR_OK) return ERR_INPUT;
        comment[strcspn(comment, "\r\n")] = '\0';
        if (strcmp(comment, "quit") == 0 || strcmp(comment, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        }else{
            //<-----------------------检验评论格式，调用写入评论函数
        }
    }
    return ERR_OK;
}



//检索界面
static int filterMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
    
    int running = 1;

    while(running){
        clearScreen();
        printf("-------------Filter Menu-------------\n\n");
        printf("1,输入“quit”返回主菜单。\n"
            "2,输入“time”按时间排序。\n"
            "3,输入“name”按名称排序。\n"
            "4,输入“comment”按评论数排序。\n\n");
        dividing_line();
        printf("请输入");
        char command[32];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        }//<---------------------------elseifbalabala
    }
    return ERR_OK;
}



//搜索界面
static int searchMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
    
    int running = 1;

    while(running){
    clearScreen();
    printf("-------------Search Menu------------\n\n");
        printf("您可以按：新闻标题关键字，作者名称，时间搜索。\n输入“quit”返回主菜单\n\n");
        dividing_line();
        printf("请输入：");
        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        }//<---------------------------elseifbalabala
    }
    return ERR_OK;
}



//个人界面
static int mymenuMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
    UserNode* user = *currentUser;

    if (user == NULL) {
        clearScreen();
        printf("请先登录。\n");
        pressToContinue();
        return ERR_NOT_LOGGED_IN;
    }
    int running = 1;
    while (running) {
        clearScreen();
        printf("---------------My Menu--------------\n\n");
        printf("向您问好！ %s。\n\n身份：%s \n", user->name, user->role == ROLE_ADMIN ? "管理员" : "普通用户");
        dividing_line();
        printf("1，输入“quit”返回主菜单。\n"
            "2，输入“publish”进入新闻发布。\n"
            "3，输入“manage”进入个人新闻管理。\n"
            "4，输入“statistic”进入新闻统计。\n"
            "5，输入“login”进入登录界面以切换账号。\n");
        if (user->role == ROLE_ADMIN) {//管理员状态
            printf("6，输入“adm_manage”进入管理员新闻管理。\n"
                "7，输入“review”进入审核。\n"
                "8，输入“user”进入用户管理。\n");
        }
        dividing_line();
        printf("请输入：");
        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            running = 0;
        } else if (strcmp(command, "publish") == 0) {
            //调用新闻发布界面
            int result = newsPublishMenu(userHead,newsHead,deletedHead,commentHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打开新闻发布界面失败，错误码：%d\n", result);
                waitTwoSeconds();
            }
        } else if (strcmp(command, "manage") == 0) {
            //调用个人新闻管理界面
            int result = newsManagementMenu(userHead,newsHead,deletedHead,commentHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打个人新闻管理界面失败，错误码：%d\n", result);
                waitTwoSeconds();
            }
        } else if (strcmp(command, "statistic") == 0) {
            //调用统计界面
            int result = statisticsMenu(userHead, newsHead, deletedHead, currentUser);
            if (result != ERR_OK) {
                printf("\n打开统计界面失败，错误码：%d\n", result);
                waitTwoSeconds();
            }
        } else if (strcmp(command, "login") == 0) {
            //调用登录
            int result = loginMenu(userHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打开登录界面失败，错误码：%d\n", result);
                waitTwoSeconds();
            }
        } else if (strcmp(command, "adm_manage") == 0&&user->role == ROLE_ADMIN) {
            //调用管理员新闻管理界面
            int result =administratorNewsManagementMenu(userHead, newsHead, deletedHead, commentHead, currentUser);
            if (result != ERR_OK) {
                printf("\n打开管理员新闻管理界面失败，错误码：%d\n", result);
                waitTwoSeconds();
            }
        } else if (strcmp(command, "review") == 0 &&user->role == ROLE_ADMIN) {
            //调用审核界面
            int result =  reviewMenu(userHead, newsHead, deletedHead,commentHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打审核界面失败，错误码：%d\n", result);
                waitTwoSeconds();
            }
        } else if (strcmp(command, "user") == 0 &&user->role == ROLE_ADMIN) {
            //调用用户管理界面
            int result = userManagementMenu(userHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打用户管理界面失败，错误码：%d\n", result);
                waitTwoSeconds();
            }
        } else {
            printf("指令错误或无权限。\n");
            waitTwoSeconds();
        }
    }
    return ERR_OK;
}

//新闻发布入口
static int newsPublishMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
        
    char command[CONTENT_LEN];
    int i = 1;
    char title[TITLE_LEN];
    char content[CONTENT_LEN];
    Category category;
    int running = 1;
    
    while (running) {
        clearScreen();
        printf("------------Publish Menu------------\n\n");
        printf("请依次输入标题，正文，最后选择类型。\n\n输入“quit”以退出。\n");
        dividing_line();
        int running = 1;
        while (running) {//循环输入标题
            printf("请输入标题：");
            if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
            if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            } else {
                int result = isValidTitle(command);//检验标题
                if (result != ERR_OK) {
                    printf("输入格式错误，错误码：%d\n", result);
                    waitTwoSeconds();
                    continue;
                } else {
                    strcpy(title, command);
                    running = 0;
                }
            }
        }
        running = 1;
        while (running) {//循环输入正文
            printf("请输入正文：");
            if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
            if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            } else {
                int result = isValidContent(command);//检验正文
                if (result != ERR_OK) {
                    printf("输入格式错误，错误码：%d\n", result);
                    waitTwoSeconds();
                    continue;
                } else {
                    strcpy(content, command);
                    running = 0;
                }
            }
        }
        running = 1;
        while (running) {//循环输入类型
            clearScreen();
            printf("类型：通知(输入“0”）,公告（输入“1”）,简讯（输入“2”）。\n");
            printf("请输入数字选择类型：");
            if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
            if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            } else {
                int result = isValidCategory(command, &category);//检验类型
                if (result != ERR_OK) {
                    printf("输入格式错误，错误码：%d\n", result);
                    waitTwoSeconds();
                    continue;
                } else {
                    running = 0;
                }
            }
        }
        int result = publishNews(*currentUser, newsHead, *deletedHead,//调用发布新闻
            title, content, category);
        if (result != ERR_OK) {
            printf("提交新闻失败，错误码：%d\n", result);
            waitTwoSeconds();
        } else {
            printf("已提交审核！");
            waitTwoSeconds();
            return ERR_OK;
        }
        
    }
    return ERR_OK;
}

//新闻管理入口
static int newsManagementMenu(UserNode * *userHead,
    NewsNode * *newsHead,
    NewsNode * *deletedHead,
    CommentNode * *commentHead,
    UserNode * *currentUser) {
    
    int running = 1;

    while(running){
        clearScreen();
        printf("--------News Management Menu--------\n");
        printf("未设计界面\n\n");
        dividing_line();
        printf("请输入：");
        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        }//<---------------------------elseifbalabala
    }
    return ERR_OK;
}

//统计入口
static int statisticsMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    UserNode** currentUser) {
        
    int running = 1;

    while(running){
        clearScreen();
    printf("-----------Statistics Menu----------\n");
    printf("未设计\n\n");
        dividing_line();
        printf("请输入：");
        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        }//<---------------------------elseifbalabala
    }
    return ERR_OK;
}

//管理员新闻管理入口
static int administratorNewsManagementMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead, 
    UserNode** currentUser) {
    
    int running = 1;
    int pageMax = 1;
    int changePage = 1;

    while(running){
        int totalNews = countNews(*newsHead);
        clearScreen();
        printf("------ADM News Management Menu------\n");
        //打印待修改新闻
        pageMax = (totalNews % 10 == 0) ? (totalNews / 10) : (totalNews / 10 + 1);//计算最大页数
        if (pageMax == 0) {//如果当前页数越界重新定页数
            changePage = 1;
        } else if (changePage > pageMax) {
            changePage = pageMax;
        }
        NewsNode* p = nextPassedNews(*newsHead);
        for (int i = 0; i < (changePage - 1) * 10 && p != NULL; i++) {//打印本页面的新闻
            p = nextPassedNews(p->next);
        }
        for (int i = 1; i <= 10 && p != NULL; i++) {
            printf("%d | %s | %s\n", i, p->title, p->submitTime);
            p = nextPassedNews(p->next);
        }

        dividing_line();
        printf("You can:\n1，输入“quit”退出系统。\n"
        );
        if (totalNews != 0) {
            printf("2，输入“news_x”（阿拉伯数字）进入第x个新闻。\n"
                "3，输入“uppage/downpage”切换至新闻列表的上一页/下一页。\n");
        }
        dividing_line();
        printf("请输入：");

        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else if (strcmp(command, "uppage") == 0) {//上一页
            if (totalNews == 0) {
                printf("指令无效，不可翻页。\n");
                waitTwoSeconds();
            } else {
                if (changePage > 1) {
                    changePage--;
                } else {
                    printf("已经是第一页，不能翻至上一页。");
                    waitTwoSeconds();
                }
            }
        } else if (strcmp(command, "downpage") == 0) {//下一页
            if (totalNews == 0) {
                printf("指令无效，不可翻页。\n");
                waitTwoSeconds();
            } else {
                if (changePage < pageMax) {
                    changePage++;
                } else {
                    printf("已经是最后一页，不能翻至下一页。");
                    waitTwoSeconds();
                }
            }
        } else if (strncmp(command, "news_", 5) == 0) {//打开新闻界面
            if (totalNews == 0) {
                printf("指令无效，无新闻开启。\n");
                waitTwoSeconds();
            } else {
                int index = 0;
                int result = parseIndex(command, &index);//检验命令
                if (result != ERR_OK) {
                    printf("输入格式错误，错误码：%d。\n", result);
                    waitTwoSeconds();
                    continue;
                } else {
                    int targetIndex = (changePage - 1) * 10 + index;
                    NewsNode* target = findPassNewsByIndex(*newsHead, targetIndex);//查找实际Id
                    if (target == NULL) {
                        printf("该序号没有待修改新闻。\n");
                        waitTwoSeconds();
                        continue;
                    }

                    //调用新闻修改界面
                    int result = changeUi(newsHead,currentUser, deletedHead,target);
                    if (result != ERR_OK) {
                        printf("错误，错误码：%d。\n", result);
                        waitTwoSeconds();
                    }
                }
            }
        } else {
            printf("输入无效，请重新输入。");//用户无效命令
            waitTwoSeconds();
        }
    }
    return ERR_OK;
}

//新闻修改详情界面
static int changeUi(NewsNode** newsHead,
    UserNode** currentUser,
    NewsNode** deletedHead,
    NewsNode* target) {

    clearScreen();
    //定义传值变量
    Category finalCategory;
    char command[32];
    int decision = 0;
    int running = 1;
    char title[TITLE_LEN];
    char content[CONTENT_LEN];

    //新闻详情
    printf("%s\n\n", target->title);
    printf("%s\n\n", target->content);
    printf("分类：%s\n", categoryText(target->category));
    dividing_line();
    printf("输入“quit”退出。\n如需修改请依次填写修改后的标题，正文。\n如需删除请输入“delet”。\n");
    while (running) {//循环输入标题
        printf("\n请输入：");
        if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else if (strcmp(command, "delet") == 0) {
            int result = deleteNews(newsHead,deletedHead,*currentUser, target->id);
            if (result != ERR_OK) {
                printf("删除失败，错误码：%d\n", result);
                waitTwoSeconds();
                return result;
            } else {
                printf("删除成功。\n");
                pressToContinue;
                return ERR_OK;
            }
        }
        else {
            int result = isValidTitle(command);//检验标题
            if (result != ERR_OK) {
                printf("输入格式错误，错误码：%d\n", result);
                waitTwoSeconds();
                continue;
            } else {
                strcpy(title, command);
                running = 0;
            }
        }
    }
    running = 1;
    while (running) {//循环输入正文
        printf("\n请输入正文：");
        if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else {
            int result = isValidContent(command);//检验正文
            if (result != ERR_OK) {
                printf("输入格式错误，错误码：%d\n", result);
                waitTwoSeconds();
                continue;
            } else {
                strcpy(content, command);
                break;
            }
        }
    }
    running = 1;
    while (running) {//循环输入类型
        printf("1，输入“1”选择通知。\n"
            "2，输入“2”选择公告。\n"
            "3，输入“3”选择简讯。\n\n");
        printf("请输入：");
        if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else {
            if (strcmp(command, "1") == 0) {
                finalCategory = Category_NOTICE;
                break;
            } else if (strcmp(command, "2") == 0) {
                finalCategory = Category_BULLETIN;
                break;
            } else if (strcmp(command, "3") == 0) {
                finalCategory = Category_NEWSLETTER;
                break;
            } else {
                printf("\n输入格式有误，请重新输入。\n");
            }
        }
    }
    //调用修改
    int result = modifyNews(*newsHead,*currentUser,target->id,title,content,finalCategory);
    if (result != ERR_OK) {
        printf("修改失败，错误码：%d\n", result);
        waitTwoSeconds();
        return result;
    }

    printf("更改成功！\n");
    pressToContinue();
    return ERR_OK;
}


//审核入口
static int reviewMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
        
    int running = 1;
    int pageMax = 0;
    int reviewPage = 1;

    while(running){
        int totalNews = countReviewNews(*newsHead);
        clearScreen();
        printf("------------Review Menu-------------\n");
        //打印待审核新闻
        pageMax = (totalNews % 10 == 0) ? (totalNews / 10) : (totalNews / 10 + 1);//计算最大页数
        if (pageMax == 0) {//如果当前页数越界重新定页数
            reviewPage = 1;
        } else if (reviewPage > pageMax) {
            reviewPage = pageMax;
        }
        NewsNode* p = nextReviewNews(*newsHead);
        for (int i = 0; i < (reviewPage - 1) * 10 && p != NULL; i++) {//打印本页面的新闻
            p = nextReviewNews(p->next);
        }
        for (int i = 1; i <= 10 && p != NULL; i++) {
            printf("%d | %s | %s\n", i, p->title, p->submitTime);
            p = nextReviewNews(p->next);
        }

        dividing_line();
        printf("You can:\n1，输入“quit”退出系统。\n"
        );
        if (totalNews != 0) {
            printf("2，输入“news_x”（阿拉伯数字）进入第x个新闻。\n"
                "3，输入“uppage/downpage”切换至新闻列表的上一页/下一页。\n");
        }
        dividing_line();
        printf("请输入：");

        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else if (strcmp(command, "uppage") == 0) {//上一页
            if (totalNews == 0) {
                printf("指令无效，不可翻页。\n");
                waitTwoSeconds();
            } else {
                if (reviewPage > 1) {
                    reviewPage--;
                } else {
                    printf("已经是第一页，不能翻至上一页。");
                    waitTwoSeconds();
                }
            }
        } else if (strcmp(command, "downpage") == 0) {//下一页
            if (totalNews == 0) {
                printf("指令无效，不可翻页。\n");
                waitTwoSeconds();
            } else {
                if (reviewPage < pageMax) {
                    reviewPage++;
                } else {
                    printf("已经是最后一页，不能翻至下一页。");
                    waitTwoSeconds();
                }
            }
        } else if (strncmp(command, "news_", 5) == 0) {//打开新闻界面
            if (totalNews == 0) {
                printf("指令无效，无新闻开启。\n");
                waitTwoSeconds();
            } else {
                int index = 0;
                int result = parseIndex(command, &index);//检验命令
                if (result != ERR_OK) {
                    printf("输入格式错误，错误码：%d。\n", result);
                    waitTwoSeconds();
                    continue;
                } else {
                    int targetIndex = (reviewPage - 1) * 10 + index;
                    NewsNode* target = findReviewNewsByIndex(*newsHead, targetIndex);//查找实际Id
                    if (target == NULL) {
                        printf("该序号没有待审核新闻。\n");
                        waitTwoSeconds();
                        continue;
                    }

                    //调用新闻审核界面
                    int result = reviewUi(newsHead, currentUser, target);
                    if (result != ERR_OK) {
                        printf("错误，错误码：%d。\n", result);
                        waitTwoSeconds();
                    }
                }
            }
        } else {
            printf("输入无效，请重新输入。");//用户无效命令
            waitTwoSeconds();
        }
    }
    return ERR_OK;
}

//审核详情页面
static int reviewUi(NewsNode** newsHead,
    UserNode** currentUser,
    NewsNode* target) {

    clearScreen();
    NewsNode* currentNews = target;//定义传值变量
    Category finalCategory;
    char command[32];
    int decision = 0;
    int running = 1;

    //新闻详情
    printf("%s\n\n", currentNews->title);
    printf("%s\n\n", currentNews->content);
    printf("建议分类：%s\n", categoryText(currentNews->category));
    dividing_line();
    printf("输入“quit”退出。\n依次选择类型与是否通过。\n");
    while (running) {//循环输入类型
        printf("1，输入“1”选择通知。\n"
            "2，输入“2”选择公告。\n"
            "3，输入“3”选择简讯。\n\n");
        printf("请输入：");
        if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else {
            if (strcmp(command, "1") == 0) {
                finalCategory = Category_NOTICE;
                break;
            } else if (strcmp(command, "2") == 0) {
                finalCategory = Category_BULLETIN;
                break;
            } else if (strcmp(command, "3") == 0) {
                finalCategory = Category_NEWSLETTER;
                break;
            } else {
                printf("输入格式有误，请重新输入。\n");
            }
        }
    }
    while (running) {//循环输入类型
        printf("1，输入“1”通过稿件。\n"
            "2，输入“2”退回稿件。\n");
        dividing_line();
        printf("请选择：");
        if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else {
            if (strcmp(command, "1") == 0) {
                decision = 1;   /* 通过 */
                break;
            } else if (strcmp(command, "2") == 0) {
                decision = 0;   /* 退回，和 reviewNews 的约定一致 */
                break;
            } else {
                printf("输入格式有误，请重新输入。\n");
            }
        }
    }
    int result = reviewNews(*newsHead, *currentUser, target->id, decision, finalCategory);//按编号打开
    if (result != ERR_OK) {
        printf("审核失败，错误码：%d\n", result);
        waitTwoSeconds();
        return result;
    }

    printf("审核成功！\n");
    pressToContinue();
    return ERR_OK;
}

//用户管理
static int userManagementMenu(UserNode** userHead,
    UserNode** currentUser) {
    
    int running = 1;

    while(running){
        clearScreen();
    printf("--------User Management Menu--------\n");
    printf("未设计界面\n\n");
        dividing_line();
        printf("请输入：");
        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        }//<---------------------------elseifbalabala
    }
    return ERR_OK;
}

//设置
static int settingMenu(UserNode** userHead) {
    
    int running = 1;

    while(running){
    printf("---------------Setting--------------\n");
    }
    return ERR_OK;
}






//统计通过新闻数量
static int countNews(NewsNode* newshead) {
    int count = 0;
    NewsNode *p = newshead;
    while (p != NULL ) {
        if(p->status == NewsStatus_PASS)count++;
        p = p->next;
    }
    return count;
}

//统计待审核新闻数量
static int countReviewNews(NewsNode* newshead) {
    int count = 0;
    NewsNode* p = newshead;
    while (p != NULL) {
        if (p->status == NewsStatus_UNDER_REVIEW)count++;
        p = p->next;
    }
    return count;
}

//跳过没通过的新闻
static NewsNode* nextPassedNews(NewsNode* p) {
    while (p != NULL && p->status != NewsStatus_PASS) {
        p = p->next;
    }
    return p;
}

//跳过不是未审核的新闻
static NewsNode* nextReviewNews(NewsNode* p) {
    while (p != NULL && p->status != NewsStatus_UNDER_REVIEW) {
        p = p->next;
    }
    return p;
}

//转译类型为字符串
const char* categoryText(Category c) {
    if (c == Category_NOTICE) {
        return "通知";
    } else if (c == Category_BULLETIN) {
        return "公告";
    } else if (c == Category_NEWSLETTER) {
        return "简讯";
    } else {
        return"未知";
    }
}


//用户输入，读取错误返回错误码
static int readInput(char* buf, int size) {
    if (buf == NULL || size <= 0) {
        return ERR_INPUT;
    }

    if (fgets(buf, size, stdin) == NULL) {//唤起输入
        if (ferror(stdin)) {
            printf("读取输入失败，程序退出。\n");
        } else {
            printf("输入结束，程序退出。\n");
        }
        waitTwoSeconds();
        pressToContinue();
        return ERR_INPUT;
    }

    buf[strcspn(buf, "\r\n")] = '\0';
    return ERR_OK;
}

//寻找目标被审核新闻
static NewsNode* findReviewNewsByIndex(NewsNode* head, int targetIndex) {
    int count = 0;

    for (NewsNode* p = head; p != NULL; p = p->next) {
        if (p->status != NewsStatus_UNDER_REVIEW) {
            continue;
        }
        count++;
        if (count == targetIndex) {
            return p;
        }
    }
    return NULL;
}

//寻找目标已通过新闻
static NewsNode* findPassNewsByIndex(NewsNode* head, int targetIndex) {
    int count = 0;

    for (NewsNode* p = head; p != NULL; p = p->next) {
        if (p->status != NewsStatus_PASS) {
            continue;
        }
        count++;
        if (count == targetIndex) {
            return p;
        }
    }
    return NULL;
}

//按id找新闻
static NewsNode* findNewsById(NewsNode* head, int id) {
    NewsNode* p = head;//查找新闻
    while (p != NULL) {
        if (p->id == id) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}


//清理屏幕
static void clearScreen(void) {
    system("cls");
}

//按键以继续
static void pressToContinue(void) {
    printf("按任意键继续...\n");
    _getch();
}

//等待2秒
static void waitTwoSeconds(void) {
    Sleep(1000);   /* 等待 2 秒，单位是毫秒 */
}
static void dividing_line(void) {
    printf("------------------------------------\n");
}


//启动和结束画面
#define UI_COLOR_DEFAULT 7
#define UI_COLOR_GRAY    8
#define UI_COLOR_GREEN   10
#define UI_COLOR_CYAN    11
#define UI_COLOR_YELLOW  14
#define UI_COLOR_WHITE   15

//设置颜色
static void setUiColor(int color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

//画进度条
static void drawProgressBar(int percent) {
    int filled = percent / 5;

    printf("\r        [");
    for (int i = 0; i < 20; i++) {
        putchar(i < filled ? '#' : '.');
    }
    printf("] %3d%%", percent);
    fflush(stdout);
}

// 启动画面
static void showStartupScreen(void) {
    clearScreen();

    setUiColor(UI_COLOR_CYAN);
    printf("\n\n");
    printf("        #####  #   #  #   #  #####  #   #  #####\n");
    printf("           #   ##  #  ##  #  #      #   #  #\n");
    printf("          #    # # #  # # #  ####   # # #  #####\n");
    printf("         #     #  ##  #  ##  #      ## ##      #\n");
    printf("        #####  #   #  #   #  #####  #   #  #####\n");

    setUiColor(UI_COLOR_YELLOW);
    printf("\n        <> C A M P U S   N E W S   S Y S T E M <>\n");

    setUiColor(UI_COLOR_GRAY);
    printf("        +----------------------------------------------+\n");
    setUiColor(UI_COLOR_WHITE);
    printf("        |    ZN NEWS  |  Version 1.0  |  UTF-8       |\n");
    setUiColor(UI_COLOR_GRAY);
    printf("        +----------------------------------------------+\n\n");

    setUiColor(UI_COLOR_GREEN);
    printf("        [BOOT] Connecting to the news core ...\n");
    for (int p = 0; p <= 100; p += 5) {
        drawProgressBar(p);
        Sleep(40);
    }
    printf("\n");

    setUiColor(UI_COLOR_YELLOW);
    printf("        [ OK ] SYSTEM READY!\n\n");

    setUiColor(UI_COLOR_WHITE);
    printf("        Press any key to enter ZN NEWS ... ");
    _getch();

    setUiColor(UI_COLOR_DEFAULT);
    clearScreen();
}

// 退出画面 
static void showExitScreen(void) {
    clearScreen();

    setUiColor(UI_COLOR_YELLOW);
    printf("\n\n");
    printf("        +----------------------------------------------------------+\n");
    printf("        |                                                          |\n");
    printf("        |         T H A N K   Y O U   F O R   U S I N G            |\n");
    printf("        |                                                          |\n");
    printf("        |             Z N   N E W S   S Y S T E M                  |\n");
    printf("        |                                                          |\n");
    printf("        +----------------------------------------------------------+\n");

    setUiColor(UI_COLOR_CYAN);
    printf("\n                  Every day has a story. Keep reading.\n");

    setUiColor(UI_COLOR_GREEN);
    printf("\n        [SHUTDOWN] Saving the last page ...\n");
    for (int p = 0; p <= 100; p += 5) {
        drawProgressBar(p);
        Sleep(30);
    }
    printf("\n");

    setUiColor(UI_COLOR_YELLOW);
    printf("        [ DONE ] Goodbye! See you next time.\n\n");

    setUiColor(UI_COLOR_DEFAULT);
    Sleep(1200);
}

