#pragma once

#include <QColor>
#include <QIcon>
#include <QPixmap>

// Crisp, theme-coloured vector icons (24x24 stroke icons rendered with QtSvg).
enum class Icon {
    Home, User, Target, Zap, Droplet, Coffee, Dumbbell, TrendingUp, Calendar, Sliders,
    LogOut, Plus, Trash, Edit, Check, ChevronLeft, ChevronRight, Sun, Moon, Monitor,
    Eye, EyeOff, Flame, Scale, Lock, Mail, Download, Copy, Activity, Clock, X, Info,
    Alert, Folder, Award, Utensils, Trophy
};

class IconProvider
{
public:
    static QPixmap pixmap(Icon icon, const QColor &color, int size);
    static QIcon icon(Icon icon, const QColor &color, int size = 20);
    static QPixmap brandLogo(int size);
};
