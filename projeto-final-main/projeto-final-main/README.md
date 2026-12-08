# Trem Automático — painel de sensores

Painel web em HTML, CSS e JavaScript com Firebase Realtime Database.

## Sensores considerados
- Parada 1: GPIO 25
- Parada 2: GPIO 27
- O código fornecido usa `SENSOR_NPN = false`, portanto considera sensor ativo em HIGH (configuração PNP com divisor de tensão).

## Estrutura esperada no Realtime Database

O ESP32 deve publicar os estados em:

```json
{
  "sensores": {
    "parada1": {
      "detectado": false,
      "atualizadoEm": 1760000000000
    },
    "parada2": {
      "detectado": true,
      "atualizadoEm": 1760000000000
    }
  }
}
```

Também é aceito `sensores/parada1: true` e `sensores/parada2: false` como booleanos simples.

A página acompanha `/sensores` em tempo real. Quando um estado muda depois da primeira leitura, ela grava um evento em `/historico` com sensor, GPIO, estado e timestamp do servidor. O histórico é exibido na tela e alimenta as estatísticas.

## Como executar
1. Confira os dados de `firebaseConfig.js` e substitua-os se necessário.
2. No Firebase Console, habilite o Realtime Database.
3. Configure as regras de leitura e escrita para os usuários autorizados. Não deixe regras públicas em produção.
4. Abra a pasta com VS Code e execute `index.html` por um servidor local (por exemplo, extensão Live Server). Módulos JavaScript não funcionam corretamente abrindo o arquivo diretamente como `file://`.

## Importante: integração com o ESP32
O sketch enviado na conversa apenas lê os GPIOs e imprime mudanças na Serial. Ele **ainda não envia dados ao Firebase**. Incluí `esp32_firebase.ino` como exemplo de firmware que mantém a leitura dos GPIOs e publica os booleanos em `/sensores/parada1/detectado` e `/sensores/parada2/detectado`, além do horário em milissegundos. Antes de gravar no ESP32:
- instale a biblioteca **Firebase ESP Client** (Mobizt);
- preencha SSID/senha do Wi-Fi;
- preencha a API key e URL do Realtime Database;
- crie um usuário de autenticação por e-mail/senha no Firebase Authentication e informe as credenciais no sketch.

O painel web não consegue ler diretamente os pinos GPIO do ESP32; o firmware precisa enviar os valores ao Firebase.

O painel grava o histórico no navegador via Firebase quando observa mudança. Para evitar duplicidade caso várias telas fiquem abertas ao mesmo tempo, em uma instalação definitiva é melhor transferir a gravação do histórico para o próprio ESP32 ou para uma Cloud Function.
