# Auditoria da extensão A157791: 106 ≤ n ≤ 162

Resultado: a execução do JavaScript fornecido terminou sem exceção. Uma segunda
implementação exaustiva em C++ também descartou todos os quartetos e produziu
exatamente o mesmo histograma para cada lado do quadrado.

## Execuções

- JavaScript: `node run.js`, com o verificador fornecido em `original.js`.
- C++: `g++ -O3 -std=c++17 independent.cpp -o /tmp/audit && /tmp/audit`.
- Total em ambas: 445.145.680 = binomial(323,4).
- Quarteto admissível já em n=106: 80.260.180 = binomial(211,4).
- Novos quartetos de 107 a 162: 364.885.500.
- Os 57 prefixos foram conferidos: o prefixo de n² pontos contém exatamente
  todos os pontos do quadrado de lado n, sem repetição.

## Por que a certificação é suficiente

A lista de observadores JavaScript é ordenada por coordenada máxima. Logo, para
`a < b < c < d`, o máximo das coordenadas de `observers[d]` é também o máximo
entre os quatro observadores. O quadrado testado tem exatamente lado
`max(106, maxCoord(Q))`. Uma testemunha oculta nele fica oculta em qualquer
quadrado maior em que esse quarteto possa atuar. Não se presume monotonicidade
do mínimo da sequência: são os pontos ocultos de cada quarteto que persistem.

Os laços enumeram cada subconjunto de quatro candidatos uma única vez. A
interseção não vazia das quatro máscaras significa que há pelo menos um ponto
oculto aos quatro, dentro do quadrado correto. As palavras completas e a máscara
da palavra final limitam a busca aos n² bits do prefixo. Se n² é múltiplo de 32,
`lastBits` vale zero e a palavra seguinte não contribui, corretamente. A
representação Int32 com sinal não afeta o teste de interseção igual ou diferente
de zero. As contagens usadas permanecem na faixa de inteiros exatos de Number.

A implementação independente muda a ordem dos candidatos, usa máscaras de 64
bits por linha e varre pontos em ordem de linhas, sem ranking e sem prefixos
quadrados. Ela calcula explicitamente o máximo das coordenadas dos quatro
observadores. Os resultados coincidem em todas as 57 entradas do histograma.

## Cobertura superior e limite do resultado

A configuração (1,1), (1,68), (1,72), (68,1), (72,1) cobre o quadrado 162×162.
Todos esses observadores já pertencem ao quadrado 106×106. Consequentemente,
cobrem cada quadrado intermediário. Junto à exclusão dos quartetos, isso prova
a(n)=5 para todo n de 106 a 162. Coberturas com menos de quatro seriam extensíveis
a quatro candidatos distintos e também ficam excluídas.

A checagem direta previamente executada encontrou, em 163, exatamente os pontos
(106,163) e (163,106) ocultos para essa configuração. Isso não exclui uma outra
configuração com cinco observadores em 163.

A execução da auditoria não alterou a proposta da OEIS nem repositórios remotos.
Os arquivos foram posteriormente publicados neste fork. Esta é uma
auditoria computacional independente de implementação, sem formalização em um
assistente de provas ou garantia de revisão editorial.
