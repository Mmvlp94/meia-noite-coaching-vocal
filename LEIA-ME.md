# Meia Noite Coaching Vocal (VST3)

Plugin da Meia Noite Produções para acompanhar e melhorar a afinação do cantor. Coloque na trilha de voz. O áudio passa **intacto**, com latência zero.

## Abas

- **AO VIVO:** nota cantada em tamanho grande, desvio em cents, medidor de afinação e linha de pitch rolando sobre o grid de notas. As notas fora do tom ficam marcadas. Verde = afinado, dourado = perto, vermelho = longe.
- **RELATÓRIO:** porcentagem do take afinado, tendência (por exemplo, "fica abaixo nos agudos"), tom, extensão vocal com região de conforto, notas para treinar (com o tempo da música) e uma sugestão de tom. O relatório só conta enquanto a DAW toca, e fica salvo no projeto. **NOVO TAKE** zera e **COPIAR RELATÓRIO** copia o texto para o WhatsApp.
- **DICAS:** aquecimento passo a passo, dicas gerais e de estúdio. São dicas gerais, que não substituem fonoaudiólogo ou otorrino.

## Controles

- **Tom da escala:** Auto (detecta pelas notas cantadas) ou escolha manual.
- **Tolerância:** quantos cents ainda contam como afinado (padrão ±20).

## Técnica

Detecção de afinação por YIN, com o áudio reduzido para ~24 kHz. Precisão medida em teste: erro máximo de ~2 cents entre 82 e 880 Hz, sem erros de oitava mesmo com fundamental fraca. A análise não julga técnica vocal nem timbre.

Fontes: Bebas Neue e Inter (SIL OFL). Código sob AGPLv3 (JUCE na licença gratuita).
