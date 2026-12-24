# circuit-solver
This program is a circuit solve that *currently* supports resistors, current sources, voltage sources, capacitors, and inductors. This is done by using SPICE netlists.

## Purpose

To create a functional circuit solver in C++ that uses SPICE netlists.

## Objective

- Find unknown voltages and currents
- Do this through Modified Nodal Analysis (MNA)
- Be able to use SPICE netlists for this

## Mathematics

This program uses MNA along with partial pivoting Gaussian elimination to actually solve the circuit.
This is represented by a system of linear equations, a coeffcient matrix $\mathbf{A}$, a variable vector $\mathbf{x}$, and a right-hand-side vector $\mathbf{b}$.

$$
\mathbf{Ax} = \mathbf{b}
$$

```math
\begin{bmatrix}
\mathbf{G} & \mathbf{B} \\
\mathbf{C} & \mathbf{D}
\end{bmatrix}
\begin{bmatrix}
\mathbf{v} \\
\mathbf{j}
\end{bmatrix}
=
\begin{bmatrix}
\mathbf{i} \\
\mathbf{e}
\end{bmatrix}
```

- $\mathbf{G}$: Conductance matrix describing node-voltage relationships.
- $\mathbf{B}$ and $\mathbf{C}$: Matrices describing connections between nodes and voltage-defined branches.
- $\mathbf{D}$: Branch-to-branch terms. For ideal independent voltage sources, this is typically zero.
- $\mathbf{v}$, $\mathbf{j}$: Unknown node voltages and currents through voltage sources/inductors
- $\mathbf{i}$, $\mathbf{e}$: Independent current and voltage source values

## Dependencies

- C++ 20/23

## Current Status

Project is in progress.

## License

MIT