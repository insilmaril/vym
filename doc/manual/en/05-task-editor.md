# Task editor {#taskeditor}

Tasks are used to easily create and maintain a "Todo-list". The taskeditor
is visible on the left side in the image below.

![](images/taskeditor.png){width="13cm"}

The default columns in the taskeditor list are:

-   Delta: This value can be manually added to the priority to change the
    automated priorization

-   Status: Shows the state and if the task is currently sleeping

-   Flags: Lists flags, which affect the priority (see above)

-   The name of task (identical to heading of branch in the map)

Priorities can be adjusted manually in the taskeditor, either by entering a
delta value or by dragging the task to a new position (more on priorities
below).

## Creating tasks

To create a task press [Shift + W]{.kbd}. The branch will get an additional flag
and its name will be visible in the taskeditor.

A task can have different states:

-   New task or just awakened task
    ![](images/flags/system/task-new.png){width="0.5cm"}

-   Not started ![](images/flags/system/task-not-started.png){width="0.5cm"}

-   Work in progress ![](images/flags/system/task-wip.png){width="0.5cm"}

-   Finished ![](images/flags/system/task-finished.png){width="0.5cm"}

You can cycle these states by pressing [W]{.kbd}.

## Reminders - let a task sleep for a while

A task may be set to "sleep", which can be used to get a reminder after a
certain amount of time. The flag will change to one of these:

-   Not started - sleeping
    ![](images/flags/system/task-new-sleeping.png){width="0.5cm"}

-   Work in progress - sleeping
    ![](images/flags/system/task-wip-sleeping.png){width="0.5cm"}

You can set the sleep time of a task should right clicking on the task flag
in the mapeditor or the task in the taskeditor. "Reset sleep" will wake up a
currently sleeping task.

Alternatively you can press [Shift-Q]{.kbd} and manually enter the sleep time,
here are some examples:

      **Input**      **Sleep**
  ------------------ ----------------------------------------------------------
          1          1 day, postpone until tomorrow morning
         365         365 days
          1w         1 week
          3h         3 hours
         10s         10 seconds
        18:00        Postpone until 6pm
      24.12.2024     Postpone until Dec 24 in 2024
      2024-12-24     Postpone until Dec 24 in 2024
   2038-12-24T21:34  Postpone until December 24 in 2038, 9:34 pm (ISO format)

## Priority of tasks

The tasks visible in the taskeditor are ordered by their *priorities*,
listed on the left side of the editor. The lower the priority number, the
more important is a task: The most important task always has priority 1.

There are several principles that influence the priority of a task:

-   Old tasks tend to bubble up, meaning theyget a higher priority over
    time. Rationale: If you have a task named "water the flowers" and you
    have postponed it now for 187 days, better delete the task. (And create
    a new task to dump the remains of the flowers.)

-   Colors in the map: If you use the Function keys to assign the colors
    red, amber, green, etc. the tasks will get a different priority
    accordingly

-   The stopsign flag ![](images/flags/stopsign.png){width="0.5cm"} will
    increase the priority. Use it for your shipstoppers…

-   The arrow up flags also move tasks up in the list

-   Sleeping tasks and finished tasks will tend to fall to the bottom of
    your task list.

-   The freshly woken up "morning tasks" will tend to pop up right at the
    top, so that they cannot be missed. Remove the "morning" state by
    pressing [W]{.kbd} once.

## Filter tasks - keeping the overview

The taskeditor has filters:

                                             **Icon**                                            **Filter**
  ---------------------------------------------------------------------------------------------- -----------------------------------------------
                      ![](../icons/taskfilter-currentmap.png){width="0.4cm"}                     Current map only, hide tasks from other maps
                      ![](../icons/taskfilter-activetask.png){width="0.4cm"}                     Active tasks only, hide finished nor sleeping
                       ![](../icons/taskfilter-newtask.png){width="0.5cm"}                       New tasks only
   ![](images/flags/arrow-up.png){width="0.4cm"} ![](images/flags/arrow2-up.png){width="0.4cm"}  Tasks with "arrow up" flags only
                       ![](../flags/system/no-arrow-up.png){width="0.4cm"}                       Only tasks without "arrow up" flags
