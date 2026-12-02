// Ponto de extensao para envio de e-mail (recuperacao de senha).
// Hoje existe apenas ConsoleEmailSender (imprime o link no console do servidor).
// Para integrar um provedor real (SMTP, SendGrid, SES...), implemente IEmailSender e
// troque a instancia criada em main.cpp. Nenhuma outra camada precisa mudar.
#pragma once
#include <iostream>
#include <string>

namespace rota {
class IEmailSender {
public:
    virtual ~IEmailSender() = default;
    virtual void sendPasswordReset(const std::string& toEmail, const std::string& name, const std::string& resetLink) = 0;
};

class ConsoleEmailSender : public IEmailSender {
public:
    void sendPasswordReset(const std::string& toEmail, const std::string& name, const std::string& resetLink) override {
        std::cout << "\n[e-mail simulado] Para: " << toEmail << " (" << name << ")\n"
                  << "                  Link de redefinição de senha: " << resetLink << "\n" << std::endl;
    }
};
} // namespace rota
