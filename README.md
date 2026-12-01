# 🔐 NexAccess — Sistema Inteligente de Controle de Acesso

O **NexAccess** é um sistema de controle de acesso desenvolvido com ESP32 e tecnologia RFID, integrado ao Firebase para gerenciamento de usuários e registro de movimentações em tempo real.

O projeto permite controlar entradas e saídas de pessoas por meio de cartões RFID, oferecendo uma interface web para administração, consulta de históricos e gerenciamento de autorizações.

## 🎯 Objetivo

Desenvolver uma solução de controle de acesso de baixo custo, utilizando Internet das Coisas (IoT), comunicação em nuvem e identificação por radiofrequência (RFID).

## ⚙️ Tecnologias utilizadas

### Hardware

- ESP32 DevKit V1
- Módulo RFID RC522
- Display OLED 0.96" (128x64)
- LEDs indicadores
- Buzzer ativo

### Software

- C++ (Arduino IDE)
- HTML5
- CSS3
- JavaScript
- Firebase Authentication
- Firebase Realtime Database
- Firebase Hosting

## 🚀 Funcionalidades

### Sistema embarcado

- Leitura de cartões RFID.
- Identificação de usuários cadastrados.
- Verificação de autorização de acesso.
- Controle de entrada e saída.
- Identificação de usuários dentro do ambiente.
- Registro automático de movimentações.
- Cálculo do tempo de permanência.
- Feedback visual pelo display OLED.
- Sinalização sonora e luminosa.
- Sincronização de data e hora via NTP.

### Painel administrativo web

- Dashboard com indicadores gerais.
- Cadastro de usuários.
- Gerenciamento de cartões RFID.
- Ativação e desativação de usuários.
- Consulta ao histórico de acessos.
- Filtros por tipo de movimentação e data.
- Integração com Firebase em tempo real.

## 🔄 Funcionamento

1. O usuário aproxima seu cartão RFID do leitor RC522.
2. O ESP32 realiza a leitura do UID.
3. O sistema consulta o cadastro do usuário no Firebase.
4. A autorização é validada.
5. Se autorizado, o sistema registra a entrada ou saída.
6. O display OLED apresenta a confirmação.
7. O painel web recebe e apresenta as movimentações.

Caso o cartão não esteja cadastrado ou o usuário esteja inativo, o acesso é negado.

## ☁️ Banco de dados

O sistema utiliza o Firebase Realtime Database para armazenar informações em diferentes estruturas:

| Caminho         | Descrição                       |
| --------------- | ------------------------------- |
| `/usuarios`     | Cadastro de usuários e cartões  |
| `/acessos`      | Histórico de movimentações      |
| `/estadoAcesso` | Estado atual de entrada e saída |

## 🌐 Como executar o projeto

### 1. Configuração do Firebase

- Crie um projeto no Firebase.
- Ative o Authentication com e-mail e senha.
- Crie um Realtime Database.
- Configure as credenciais no código do ESP32 e no JavaScript.
- Configure as regras de segurança do banco de dados.

### 2. Executar o painel web

Instale o Firebase CLI:

```bash
npm install -g firebase-tools
```

Faça login:

```bash
firebase login
```

Inicialize o Hosting:

```bash
firebase init hosting
```

Publique o sistema:

```bash
firebase deploy
```

### 3. Configuração do ESP32

- Abra o código na Arduino IDE.
- Instale as bibliotecas necessárias.
- Configure as credenciais de Wi-Fi e Firebase.
- Selecione a placa ESP32.
- Faça o upload do código.

## 🔒 Segurança

As credenciais de acesso não devem ser publicadas no repositório. Utilize configurações privadas e regras adequadas de autenticação e autorização no Firebase.

## 👨‍💻 Desenvolvimento

Projeto desenvolvido como iniciativa acadêmica na área de Engenharia de Software, explorando conceitos de Internet das Coisas (IoT), sistemas embarcados, banco de dados em nuvem e desenvolvimento web.

##
