# Pidgin-OSCAR

[English version](README.md)

Плагин ICQ и AIM (OSCAR) для Pidgin 2.x под Windows, доработанный для
современных ICQ-серверов: **KICQ** (kicq.ru), **MandarinIM** и **Jimm.Online**.
Основан на коде OSCAR из [pidgin/retro-prpl](https://github.com/pidgin/retro-prpl).

![Скриншот](Screenshots/Pidgin_OSCAR_ICQ_AIM_Plugin.png)

## Возможности

- Выбор сервера в поле *Network* на вкладке «Дополнительно» учётной записи:
  KICQ, MandarinIM, Jimm.Online или Custom (свой).
- Вход по MD5 по умолчанию, по желанию старый вход XOR, TLS на Jimm.Online.
- Офлайн-сообщения на KICQ.
- **Account Names** (`accountnames.dll`): показывает учётную запись рядом с
  именем каждого контакта и добавляет сортировку
  *Собеседники > Сортировать > By account*. Работает для всех протоколов.

## Установка

Плагин разработан для портативной версии Pidgin.
Если он не работает в обычной версии, установите Portable Apps
https://portableapps.com/ и установите Pidgin внутри Portable Apps. Затем
скопируйте файлы плагина в соответствующие папки внутри папки Portable Pidgin.

1. Закройте Pidgin.
2. Скопируйте содержимое `build-win32/portable` в папку программы Pidgin
   (для Pidgin Portable: `PidginPortable\App\Pidgin`):
   - `plugins\libicq.dll`, `plugins\libaim.dll`, `plugins\accountnames.dll`
   - `pixmaps\pidgin\...` (значки протоколов и эмблемы)
3. Запустите Pidgin, добавьте учётную запись ICQ и выберите *Network* на
   вкладке «Дополнительно».
4. Для Account Names: *Средства > Модули*, включите «Account Names».

## Сборка

`sh build-win32.sh` в Git Bash, 32-битный mingw GCC 4.4
(по умолчанию `D:/QtSDK/mingw/bin`). Результат появится в `build-win32/portable`.

## Лицензия

GPL v2 или новее, см. [COPYING](COPYING).
