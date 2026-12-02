-- Rota Vocacional - schema completo (MySQL 8.x). Cria o banco e todas as tabelas.
-- Equivale a database/migrations/V001__criar_tabelas.sql.
CREATE DATABASE IF NOT EXISTS rota_vocacional CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci;
USE rota_vocacional;
SET NAMES utf8mb4;

-- =====================================================================
-- Rota Vocacional - V001: estrutura inicial do banco (MySQL 8.x)
-- Somente estrutura. Os dados iniciais ficam em database/seeds/.
-- =====================================================================

CREATE TABLE IF NOT EXISTS schema_migrations (
  version     VARCHAR(20)  NOT NULL PRIMARY KEY,
  description VARCHAR(200) NOT NULL,
  applied_at  DATETIME     NOT NULL DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB;

-- ---------- Usuarios e autenticacao ----------
CREATE TABLE users (
  id              BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  name            VARCHAR(120) NOT NULL,
  email           VARCHAR(190) NOT NULL,
  password_hash   VARCHAR(255) NOT NULL,
  birth_date      DATE NULL,
  city            VARCHAR(120) NULL,
  education_level VARCHAR(60)  NULL,
  created_at      DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at      DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  UNIQUE KEY uq_users_email (email)
) ENGINE=InnoDB;

-- Tokens de recuperacao de senha (guardamos apenas o hash SHA-256 do token).
CREATE TABLE password_resets (
  id         BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  user_id    BIGINT UNSIGNED NOT NULL,
  token_hash CHAR(64) NOT NULL,
  expires_at DATETIME NOT NULL,
  used_at    DATETIME NULL,
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  UNIQUE KEY uq_password_resets_token (token_hash),
  KEY idx_password_resets_user (user_id),
  CONSTRAINT fk_password_resets_user FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB;

-- Tokens JWT revogados no logout (identificados pelo campo "jti").
CREATE TABLE revoked_tokens (
  jti        CHAR(32) NOT NULL PRIMARY KEY,
  expires_at DATETIME NOT NULL,
  revoked_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  KEY idx_revoked_tokens_expires (expires_at)
) ENGINE=InnoDB;

-- ---------- Areas profissionais, caracteristicas e profissoes ----------
CREATE TABLE professional_areas (
  id            INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  slug          VARCHAR(60)  NOT NULL,
  name          VARCHAR(120) NOT NULL,
  description   VARCHAR(500) NOT NULL,
  icon          VARCHAR(16)  NOT NULL DEFAULT '',
  color         VARCHAR(7)   NOT NULL DEFAULT '#6B4EE6',
  display_order INT NOT NULL DEFAULT 0,
  UNIQUE KEY uq_areas_slug (slug)
) ENGINE=InnoDB;

-- Caracteristicas (interesses e habilidades) medidas pelo questionario.
CREATE TABLE traits (
  id          INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  slug        VARCHAR(60)  NOT NULL,
  name        VARCHAR(120) NOT NULL,
  kind        ENUM('interesse','habilidade') NOT NULL,
  description VARCHAR(300) NOT NULL,
  UNIQUE KEY uq_traits_slug (slug)
) ENGINE=InnoDB;

-- Perfil de cada area: quanto cada caracteristica pesa (1 a 5) naquela area.
CREATE TABLE area_traits (
  area_id  INT UNSIGNED NOT NULL,
  trait_id INT UNSIGNED NOT NULL,
  weight   TINYINT UNSIGNED NOT NULL,
  PRIMARY KEY (area_id, trait_id),
  CONSTRAINT fk_area_traits_area  FOREIGN KEY (area_id)  REFERENCES professional_areas(id) ON DELETE CASCADE,
  CONSTRAINT fk_area_traits_trait FOREIGN KEY (trait_id) REFERENCES traits(id) ON DELETE CASCADE,
  CONSTRAINT ck_area_traits_weight CHECK (weight BETWEEN 1 AND 5)
) ENGINE=InnoDB;

CREATE TABLE professions (
  id                 INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  slug               VARCHAR(80)  NOT NULL,
  name               VARCHAR(150) NOT NULL,
  description        TEXT NOT NULL,
  area_id            INT UNSIGNED NOT NULL,
  activities         JSON NOT NULL,
  skills             JSON NOT NULL,
  education          VARCHAR(500) NOT NULL,
  work_possibilities JSON NOT NULL,
  UNIQUE KEY uq_professions_slug (slug),
  KEY idx_professions_area (area_id),
  KEY idx_professions_name (name),
  CONSTRAINT fk_professions_area FOREIGN KEY (area_id) REFERENCES professional_areas(id)
) ENGINE=InnoDB;

-- Areas de afinidade secundarias de cada profissao.
CREATE TABLE profession_related_areas (
  profession_id INT UNSIGNED NOT NULL,
  area_id       INT UNSIGNED NOT NULL,
  PRIMARY KEY (profession_id, area_id),
  CONSTRAINT fk_pra_profession FOREIGN KEY (profession_id) REFERENCES professions(id) ON DELETE CASCADE,
  CONSTRAINT fk_pra_area       FOREIGN KEY (area_id)       REFERENCES professional_areas(id) ON DELETE CASCADE
) ENGINE=InnoDB;

-- ---------- Questionario (conteudo editavel por dados) ----------
CREATE TABLE questionnaires (
  id          INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  code        VARCHAR(40)  NOT NULL,
  title       VARCHAR(160) NOT NULL,
  description VARCHAR(500) NOT NULL,
  version     INT NOT NULL DEFAULT 1,
  is_active   TINYINT(1) NOT NULL DEFAULT 1,
  created_at  DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  UNIQUE KEY uq_questionnaires_code (code)
) ENGINE=InnoDB;

CREATE TABLE questions (
  id               INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  questionnaire_id INT UNSIGNED NOT NULL,
  code             VARCHAR(20)  NOT NULL,
  step_number      INT NOT NULL,
  step_title       VARCHAR(120) NOT NULL,
  step_description VARCHAR(300) NOT NULL DEFAULT '',
  text             VARCHAR(500) NOT NULL,
  display_order    INT NOT NULL,
  is_required      TINYINT(1) NOT NULL DEFAULT 1,
  is_active        TINYINT(1) NOT NULL DEFAULT 1,
  UNIQUE KEY uq_questions_code (questionnaire_id, code),
  KEY idx_questions_order (questionnaire_id, step_number, display_order),
  CONSTRAINT fk_questions_questionnaire FOREIGN KEY (questionnaire_id) REFERENCES questionnaires(id)
) ENGINE=InnoDB;

CREATE TABLE question_options (
  id            INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  question_id   INT UNSIGNED NOT NULL,
  code          VARCHAR(10)  NOT NULL,
  label         VARCHAR(300) NOT NULL,
  display_order INT NOT NULL,
  UNIQUE KEY uq_options_code (question_id, code),
  UNIQUE KEY uq_options_question_id (question_id, id),
  CONSTRAINT fk_options_question FOREIGN KEY (question_id) REFERENCES questions(id) ON DELETE CASCADE
) ENGINE=InnoDB;

-- Quanto cada alternativa contribui (0 a 3) para cada caracteristica.
CREATE TABLE option_traits (
  option_id INT UNSIGNED NOT NULL,
  trait_id  INT UNSIGNED NOT NULL,
  weight    TINYINT UNSIGNED NOT NULL,
  PRIMARY KEY (option_id, trait_id),
  CONSTRAINT fk_option_traits_option FOREIGN KEY (option_id) REFERENCES question_options(id) ON DELETE CASCADE,
  CONSTRAINT fk_option_traits_trait  FOREIGN KEY (trait_id)  REFERENCES traits(id) ON DELETE CASCADE,
  CONSTRAINT ck_option_traits_weight CHECK (weight BETWEEN 0 AND 3)
) ENGINE=InnoDB;

-- ---------- Respostas dos usuarios ----------
-- Uma "resposta ao questionario" e uma tentativa de um usuario.
CREATE TABLE questionnaire_responses (
  id               BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  user_id          BIGINT UNSIGNED NOT NULL,
  questionnaire_id INT UNSIGNED NOT NULL,
  status           ENUM('in_progress','completed') NOT NULL DEFAULT 'in_progress',
  started_at       DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at       DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  completed_at     DATETIME NULL,
  KEY idx_qr_user_status (user_id, status),
  KEY idx_qr_user_started (user_id, started_at),
  CONSTRAINT fk_qr_user          FOREIGN KEY (user_id)          REFERENCES users(id) ON DELETE CASCADE,
  CONSTRAINT fk_qr_questionnaire FOREIGN KEY (questionnaire_id) REFERENCES questionnaires(id)
) ENGINE=InnoDB;

-- A chave estrangeira composta garante que a alternativa pertence a pergunta.
CREATE TABLE answers (
  id          BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  response_id BIGINT UNSIGNED NOT NULL,
  question_id INT UNSIGNED NOT NULL,
  option_id   INT UNSIGNED NOT NULL,
  answered_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  UNIQUE KEY uq_answers_response_question (response_id, question_id),
  KEY idx_answers_option (option_id),
  CONSTRAINT fk_answers_response FOREIGN KEY (response_id) REFERENCES questionnaire_responses(id) ON DELETE CASCADE,
  CONSTRAINT fk_answers_option_question FOREIGN KEY (question_id, option_id) REFERENCES question_options(question_id, id)
) ENGINE=InnoDB;

-- ---------- Resultados ----------
CREATE TABLE vocational_results (
  id          BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  response_id BIGINT UNSIGNED NOT NULL,
  user_id     BIGINT UNSIGNED NOT NULL,
  created_at  DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  UNIQUE KEY uq_results_response (response_id),
  KEY idx_results_user (user_id, created_at),
  CONSTRAINT fk_results_response FOREIGN KEY (response_id) REFERENCES questionnaire_responses(id) ON DELETE CASCADE,
  CONSTRAINT fk_results_user     FOREIGN KEY (user_id)     REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB;

CREATE TABLE result_areas (
  result_id     BIGINT UNSIGNED NOT NULL,
  area_id       INT UNSIGNED NOT NULL,
  rank_position INT NOT NULL,
  score_percent DECIMAL(5,1) NOT NULL,
  explanation   TEXT NOT NULL,
  PRIMARY KEY (result_id, area_id),
  CONSTRAINT fk_result_areas_result FOREIGN KEY (result_id) REFERENCES vocational_results(id) ON DELETE CASCADE,
  CONSTRAINT fk_result_areas_area   FOREIGN KEY (area_id)   REFERENCES professional_areas(id)
) ENGINE=InnoDB;

CREATE TABLE result_traits (
  result_id     BIGINT UNSIGNED NOT NULL,
  trait_id      INT UNSIGNED NOT NULL,
  rank_position INT NOT NULL,
  score_percent DECIMAL(5,1) NOT NULL,
  PRIMARY KEY (result_id, trait_id),
  CONSTRAINT fk_result_traits_result FOREIGN KEY (result_id) REFERENCES vocational_results(id) ON DELETE CASCADE,
  CONSTRAINT fk_result_traits_trait  FOREIGN KEY (trait_id)  REFERENCES traits(id)
) ENGINE=InnoDB;

CREATE TABLE result_professions (
  result_id     BIGINT UNSIGNED NOT NULL,
  profession_id INT UNSIGNED NOT NULL,
  rank_position INT NOT NULL,
  score_percent DECIMAL(5,1) NOT NULL,
  PRIMARY KEY (result_id, profession_id),
  CONSTRAINT fk_result_prof_result     FOREIGN KEY (result_id)     REFERENCES vocational_results(id) ON DELETE CASCADE,
  CONSTRAINT fk_result_prof_profession FOREIGN KEY (profession_id) REFERENCES professions(id)
) ENGINE=InnoDB;

INSERT INTO schema_migrations (version, description) VALUES ('V001', 'Criar tabelas iniciais');
