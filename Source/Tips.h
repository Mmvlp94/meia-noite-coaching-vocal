#pragma once
#include <JuceHeader.h>

// Textos da aba DICAS (gerais e seguros; nao substituem fonoaudiologo/otorrino)
namespace tips
{
    inline juce::String warmup()
    {
        return juce::String (juce::CharPointer_UTF8 (
"AQUECIMENTO (cerca de 8 minutos)\n"
"\n"
"1. Respira\xc3\xa7\xc3\xa3o (1 min)\n"
"Inspire pelo nariz em 4 tempos, sentindo as costelas e a barriga expandirem. Solte o ar num \"sss\" cont\xc3\xadnuo por 8 a 12 tempos. Repita 4 vezes.\n"
"\n"
"2. Relaxamento (1 min)\n"
"Solte os ombros, gire o pesco\xc3\xa7o devagar para os dois lados, massageie a mand\xc3\xad" "bula com as pontas dos dedos e boceje com calma.\n"
"\n"
"3. Vibra\xc3\xa7\xc3\xa3o de l\xc3\xa1" "bios ou l\xc3\xadngua (2 min)\n"
"Fa\xc3\xa7" "a \"brrr\" com os l\xc3\xa1" "bios (ou \"trrr\" com a l\xc3\xadngua) em notas confort\xc3\xa1veis. Depois deslize do grave ao agudo e volte.\n"
"\n"
"4. Sirene em \"U\" ou \"NG\" (1 min)\n"
"Suba do grave ao agudo e des\xc3\xa7" "a, como uma sirene, bem suave e sem for\xc3\xa7" "ar o topo.\n"
"\n"
"5. Canudo (1 min)\n"
"Cante escalas simples soprando por um canudo (ou num \"vvv\"). Ajuda a equilibrar a voz com pouco esfor\xc3\xa7o.\n"
"\n"
"6. Escalas em vogais (2 min)\n"
"Cinco notas subindo e descendo (1-2-3-4-5-4-3-2-1) em \"M\xc3\x81\", \"M\xc3\x89\", \"MI\", \"M\xc3\x93\" e \"MU\". Suba meio tom a cada repeti\xc3\xa7\xc3\xa3o, sempre dentro do conforto.\n"
"\n"
"7. Trecho da m\xc3\xbasica (1 min)\n"
"Cante a parte mais dif\xc3\xad" "cil da m\xc3\xbasica em volume m\xc3\xa9" "dio antes de gravar.\n"
"\n"
"Se doer, arranhar ou cansar, pare. Aquecimento n\xc3\xa3o deve machucar."));
    }

    inline juce::String general()
    {
        return juce::String (juce::CharPointer_UTF8 (
"DICAS GERAIS\n"
"\n"
"\xe2\x80\xa2 Hidrata\xc3\xa7\xc3\xa3o: beba \xc3\xa1gua ao longo do dia, n\xc3\xa3o s\xc3\xb3 na hora de cantar. A voz agradece a hidrata\xc3\xa7\xc3\xa3o de horas antes.\n"
"\n"
"\xe2\x80\xa2 Sono e descanso: voz cansada desafina mais. Dormir bem na v\xc3\xa9spera da grava\xc3\xa7\xc3\xa3o faz diferen\xc3\xa7" "a.\n"
"\n"
"\xe2\x80\xa2 Antes de gravar, evite gritar ou falar muito alto. Sussurrar por muito tempo tamb\xc3\xa9m cansa a voz.\n"
"\n"
"\xe2\x80\xa2 Postura: em p\xc3\xa9, p\xc3\xa9s na largura dos ombros, joelhos destravados, pesco\xc3\xa7o alinhado e queixo solto.\n"
"\n"
"\xe2\x80\xa2 Evite pigarrear. Prefira engolir ou tomar um gole de \xc3\xa1gua.\n"
"\n"
"\xe2\x80\xa2 Caf\xc3\xa9, \xc3\xa1lcool e ar-condicionado forte ressecam. Compense com mais \xc3\xa1gua.\n"
"\n"
"\xe2\x80\xa2 Fa\xc3\xa7" "a pausas: a cada 20 ou 30 minutos de canto, descanse alguns minutos em sil\xc3\xaancio.\n"
"\n"
"\xe2\x80\xa2 Rouquid\xc3\xa3o, dor ou perda de voz por mais de 2 semanas: procure um otorrino ou fonoaudi\xc3\xb3logo. Estas dicas s\xc3\xa3o gerais e n\xc3\xa3o substituem uma avalia\xc3\xa7\xc3\xa3o profissional."));
    }

    inline juce::String studio()
    {
        return juce::String (juce::CharPointer_UTF8 (
"DICAS DE EST\xc3\x9a" "DIO\n"
"\n"
"\xe2\x80\xa2 Microfone: fique a cerca de um palmo (15 a 20 cm) e use o pop filter. Mantenha a mesma dist\xc3\xa2ncia o take inteiro e afaste um pouco nas notas fortes.\n"
"\n"
"\xe2\x80\xa2 Retorno (fone): volume confort\xc3\xa1vel, nunca alto demais. Tirar um lado do fone da orelha ajuda muita gente a afinar melhor.\n"
"\n"
"\xe2\x80\xa2 Est\xc3\xa1 desafinando? Pe\xc3\xa7" "a mais da sua voz no retorno, ou mais do instrumento que d\xc3\xa1 a harmonia (piano, viol\xc3\xa3o).\n"
"\n"
"\xe2\x80\xa2 Nervosismo: respire em 4 tempos, segure 4, solte em 6. Grave uma passada \"de aquecimento\" sem compromisso. Muitas vezes ela vira o melhor take.\n"
"\n"
"\xe2\x80\xa2 Interprete o texto: cante para algu\xc3\xa9m imagin\xc3\xa1rio. Pensar no que a letra diz melhora afina\xc3\xa7\xc3\xa3o e emo\xc3\xa7\xc3\xa3o ao mesmo tempo.\n"
"\n"
"\xe2\x80\xa2 Marque na letra onde vai respirar, principalmente antes das frases longas.\n"
"\n"
"\xe2\x80\xa2 Entre os takes, beba \xc3\xa1gua em temperatura ambiente e descanse a voz em sil\xc3\xaancio.\n"
"\n"
"\xe2\x80\xa2 Frase dif\xc3\xad" "cil? Grave em partes menores. Insistir 20 vezes seguidas cansa e piora a afina\xc3\xa7\xc3\xa3o."));
    }
}
