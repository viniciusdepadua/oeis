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
- `run.js`: executa o verificador e confere os 57 prefixos quadrados.
- `independent.cpp`: outra ordem dos observadores, máscaras por linha de 64 bits,
  sem a ordenação de pontos por pontuação.
- `js-result.json`, `cpp-result.json`: registros das duas execuções completas.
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
a=json.loads(Path('js-result.json').read_text())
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
