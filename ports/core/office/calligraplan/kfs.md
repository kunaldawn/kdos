## About

Calligra Plan is KDE's project planner: tasks, resources and costs, with Gantt charts.
`calligraplanwork` is the small program for a team member's own tasks.

## Notes

- **It cannot import Microsoft Project files.** The converter ships as a compiled Java archive, which
  KDOS does not install, so `build.sh` removes it, its filter and its file-type list. That list would
  also claim every `.xml` file as a project.
- **It has no report designer.** KReport and KPropertyWidgets are not ports.
