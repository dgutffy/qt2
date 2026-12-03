# 实验3　QtSQL 与 View/Model 医院诊疗系统

学号：2024414290209　姓名：樊丰源

## 运行环境
Qt 5.12.11 + MinGW 7.3（Qt 6.7.3 亦可编译）

## 运行方法
1. Qt Creator 打开 `SY3.pro`
2. 执行 qmake → 构建 → 运行
3. 数据库 `sy3.db` 与可执行文件放在同一目录即可（程序也会向上级目录查找）

## 数据库
SQLite，五张表：User、Patient、Department、Doctor、History

默认账号：admin / 123456

## 功能
- 登录校验（区分用户名不存在 / 密码错误）、注册
- 患者信息列表显示、按姓名或身份证查询、新增、修改、删除（删除二次确认）
- 性别列使用自定义代理（QStyledItemDelegate + QComboBox）
- 选做：医生、科室信息列表查看
