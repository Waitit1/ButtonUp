import QtQuick
import QtQuick.Controls

Row {
    TextField {
        id: passwordField
        placeholderText: "Пароль"
        echoMode: showPassword.checked
                  ? TextInput.Normal
                  : TextInput.Password
    }

    ToolButton {
        id: showPassword
        text: "👁"
        checkable: true
    }
}