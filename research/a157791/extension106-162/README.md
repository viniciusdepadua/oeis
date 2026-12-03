# A157791: extensão e auditoria até n=162

**a(n)=5 para 106 ≤ n ≤ 162.** Este diretório contém o verificador JavaScript
fornecido por viniciusdepadua e uma implementação exaustiva independente em C++.
Ambos descartaram todos os 445.145.680 quartetos admissíveis até n=162,
com histogramas idênticos nos 57 tamanhos. A cobertura superior é dada por
(1,1), (1,68), (1,72), (68,1), (72,1).

Leia [o relatório](AUDIT.md) para o argumento de certificação e a análise das
operações de bits. A busca usa o piso de 106: cada quarteto é testado no lado
max(106, máximo das coordenadas dos quatro observadores). Uma testemunha
oculta nesse quadrado continua oculta em qualquer quadrado maior.

## Arquivos

- `original.js`: verificador JavaScript fornecido pelo contribuinte.
- `verify.js`: módulo com preparação, validação dos prefixos, testemunha e enumeração.
- `run.js`: executa a versão otimizada e grava `optimized-result.json` (ou o caminho informado).
- `test.js`: casos de cobertura real, limites de palavras, entradas inválidas e comparação exaustiva.
- `benchmark.js`: compara o original com e sem VM à versão otimizada, em processos separados.
- `independent.cpp`: outra ordem dos observadores, máscaras por linha de 64 bits,
  sem a ordenação de pontos por pontuação.
- `js-result.json`, `cpp-result.json`: registros das duas execuções completas originais.
- `optimized-result.json`: execução completa da versão otimizada.
- `benchmark-result.json`: medições, ambiente e hashes dos códigos medidos.
- `extended_b157791.txt`: tabela candidata até 162, combinando a extensão anterior
  de 88 a 105 e a extensão aqui auditada de 106 a 162.

## Reproduzir

Requer Node.js, Python 3 e compilador C++17.

```sh
node run.js
g++ -O3 -std=c++17 independent.cpp -o /tmp/a157791-independent
/tmp/a157791-independent > cpp-result.json
python3 - <<'PYTHON'
import json, math
from pathlib import Path
a=json.loads(Path('optimized-result.json').read_text())
b=json.loads(Path('cpp-result.json').read_text())
assert a['histogram']==b['histogram']
assert a['total']==b['total']==math.comb(323,4)==445145680
assert a['histogram'][106]==math.comb(211,4)==80260180
print('As duas enumerações completas conferem.')
PYTHON
```

Em 163, esta configuração falha exatamente em (106,163) e (163,106).
Isso não determina a(163); outras configurações com cinco não foram excluídas.
Esta publicação não altera a proposta em revisão na OEIS.

## Organização e desempenho

O verificador JavaScript original fica em `original.js` como referência auditada.
O módulo `verify.js` separa a construção dos candidatos, a ordenação dos pontos,
a validação dos prefixos, a criação das máscaras e a certificação. Não há
execução dinâmica por VM. Os 57 prefixos são conferidos em uma passagem pelos
pontos, sem reconstruir um conjunto para cada tamanho de quadrado.

No laço exaustivo, as interseções da primeira palavra para pares e trios são
reutilizadas. Quando essa palavra já fornece um ponto oculto, o quarteto é
descartado imediatamente. A busca nas palavras restantes e a máscara final
continuam disponíveis quando necessário. Os descartes são acumulados por último
observador, reduzindo escritas no histograma. Cada quarteto continua enumerado.

Há também validação de que os cinco observadores são distintos, pertencem aos
lados permitidos e já cabem no primeiro quadrado certificado. A função exportada
`certify({ firstN, maxN, witness })` aceita `witness: null` para certificar apenas
o limite inferior. Um quarteto que cobre o quadrado produz `PossibleCoverError`
com o tamanho e as coordenadas para inspeção.

### Medições

Node v24.22.3, Linux x64, AMD EPYC 9V74. Medianas de três processos novos por
versão; execuções sequenciais em ordem rotativa. Todas as execuções compararam
o resultado completo ao certificado C++.

| Versão | Mediana |
| --- | ---: |
| Original em VM, sem a antiga conferência repetida de prefixos | 9,291 s |
| Original executado diretamente | 3,487 s |
| Otimizado, incluindo prefixos e testemunha | 2,333 s |

O ganho observado foi de aproximadamente 3,98× sobre a VM e 1,49× sobre o
original direto. Os valores dependem do ambiente. A implementação independente
C++ mantém sua representação distinta para conferir o certificado.

```sh
node --test test.js
node benchmark.js 3
node run.js /tmp/a157791-result.json
```

Os nove testes passaram, incluindo a comparação de todos os 445.145.680
quartetos com os dois histogramas publicados. Nenhuma submissão à OEIS é feita
por esses comandos.
