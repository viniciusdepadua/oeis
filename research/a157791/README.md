# Extensão candidata da OEIS A157791

Resultados computacionais nesta branch: **a(n) = 5 para 88 ≤ n ≤ 162**, **a(n) = 6 para 163 ≤ n ≤ 202** e **a(n) = 7 para 203 ≤ n ≤ 231**. A [tabela consolidada](extended_b157791.txt) inclui os 231 termos.

A primeira ocorrência de sete está documentada na [certificação de 201 a 219](extension201-219/README.md). Os novos subconjuntos testemunha, a extensão de 221 a 231 e os testes de dominância, programação linear, SAT e busca de coberturas grandes estão no [relatório dos experimentos](experiments/README.md).

A sequência pede o menor número de observadores em dois lados adjacentes de
uma grade n×n que enxergam todos os seus pontos. Usamos coordenadas de 1 a n,
com observadores nos lados x=1 ou y=1. Um ponto é visível quando
gcd(|x-u|, |y-v|) ≤ 1, seguindo o programa da própria entrada, que considera
um observador como cobrindo também sua posição.

## Certificação original: 88 a 105

O conjunto **{(1,1), (1,42), (1,44), (42,1), (44,1)}** cobre a grade 105×105,
como conferido por `verify.py`, apenas com aritmética inteira. Como os
observadores têm coordenadas no máximo 44, o conjunto é admissível e cobre
também cada uma das grades menores entre 88 e 105.

Para provar minimalidade, `check_lower.cpp` percorre **todas** as combinações
de quatro pontos dos 2n−1 candidatos, separadamente para cada n de 88 a 105.
Para cada combinação encontra pelo menos um ponto não visível pelos quatro.
Conjuntos de menos de quatro também ficam excluídos: se cobrissem a grade,
poderiam ser completados até quatro pontos distintos sem perder cobertura.

Esse verificador usa interseções de máscaras de bits e não depende de um
otimizador. `lower_bounds.json` registra o número de combinações testadas;
em cada caso ele coincide com binomial(2n−1,4).

O otimizador SciPy/HiGHS foi usado para procurar configurações. Em n=88,
ele encontrou cinco pontos mas atingiu o limite de tempo sem provar a
optimalidade. A prova de minimalidade vem da enumeração independente.
Em n=100, uma busca de viabilidade limitada a cinco observadores encontrou
o conjunto comum acima. O limite de tempo não afeta sua validação inteira.

Controles: enumeração Python reproduz os valores conhecidos de n=1 a 11;
o verificador C++ encontra uma cobertura de quatro para n=25 e exclui todas
para n=26, reproduzindo a transição publicada.

## Reproduzir

Python 3 e compilador C++17 bastam para conferir a certificação original até 105:

```sh
cd research/a157791
g++ -O3 -std=c++17 check_lower.cpp -o /tmp/a157791-check
python3 - <<'PY'
import json, subprocess
from pathlib import Path
saved = json.loads(Path('lower_bounds.json').read_text())
for expected in saved:
    actual = json.loads(subprocess.check_output(
        ['/tmp/a157791-check', str(expected['n'])], text=True))
    assert actual == expected, (actual, expected)
print('Todas as enumerações reproduzidas.')
PY
python3 verify.py
```

Para explorar outras grades: `python3 solve.py 191 --seconds 60` (requer
NumPy e SciPy; execução original com SciPy 1.17.0). Nenhum resultado para
n=191 é afirmado. A configuração de seis observadores falha ali em
(106,191) e (191,106), o que não exclui outros conjuntos de seis.

## Fontes e alcance da novidade

- Entrada: https://oeis.org/A157791/internal
- Tabela: https://oeis.org/A157791/b157791.txt (`baseline.txt`).
- Espelho oficial: https://github.com/oeis/oeisdata/blob/main/seq/A157/A157791.seq
  (`entry.seq`, revisão da entrada #15, de 16/02/2025).
- Repositório usado: https://github.com/sidneycadot/oeis
  (checkout ddcbe9d0c29c6d662849aed100547b12afa1eb5b).

As duas fontes consultadas terminam em 87. Uma busca web por `"A157791" "88"`
não retornou resultados. A extensão é nova **em relação às tabelas consultadas**;
isso não demonstra ausência em toda a literatura ou em trabalhos privados.
O repositório usado reúne ferramentas e não é o canal oficial de edição da OEIS.
A extensão inicial até 105 foi enviada à OEIS e recebeu ajustes de apresentação
do editor. A proposta existente é https://oeis.org/draft/A157791; seu estado
nesse endereço é a referência para distinguir submissão de aceitação.

## Extensão posterior até n=162

A extensão de 106 a 162 foi reproduzida com duas implementações exaustivas.
Veja [os verificadores, resultados e relatório](extension106-162/README.md).
O resultado anterior e suas evidências permanecem documentados acima.

## Extensão posterior: a(163) = 6 e termos até n=190

A busca exaustiva excluiu todos os conjuntos de cinco e uma configuração
com seis cobre até 190. Veja [a certificação completa de 163 a 190](extension163-190/README.md).

## Extensão posterior: seis observadores até n=200

Uma configuração assimétrica sem o canto cobre até 200. A exclusão de cinco
foi reproduzida por duas implementações. Veja [a extensão de 191 a 200](extension191-200/README.md).

## Certificação direta de a(220) = 7

A busca ancorada e a reflexão excluíram seis observadores em 220, e sete
foram verificados por MDC. Veja [o certificado do termo 220](term220/README.md).
A extensão posterior identificou a transição em 203 e completou o intervalo.
