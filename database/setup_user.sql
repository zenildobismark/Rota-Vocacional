-- Cria um usuario dedicado para a aplicacao (recomendado em vez de usar o root).
-- ANTES DE EXECUTAR: troque a senha abaixo por uma senha sua e use a mesma no arquivo backend/.env
CREATE USER IF NOT EXISTS 'rota_app'@'localhost' IDENTIFIED BY 'TroqueEstaSenha_123';
GRANT SELECT, INSERT, UPDATE, DELETE ON rota_vocacional.* TO 'rota_app'@'localhost';
FLUSH PRIVILEGES;
