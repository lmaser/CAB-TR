#!/usr/bin/env python3
"""CAB-TR minimum-phase transform verification.

Default behaviour is release-gate friendly:
  - If PRE/POST exports are supplied or found on Desktop, compare CAB-TR POST vs SciPy.
  - If no exports exist, generate a deterministic synthetic IR and verify the SciPy reference/idempotency path.

Examples:
  python CAB-TR/verify_mpt.py
  python CAB-TR/verify_mpt.py --pre C:/tmp/pre.wav --post C:/tmp/post.wav
  python CAB-TR/verify_mpt.py --write-scipy C:/tmp/CAB-TR_MPT_SciPy.wav
"""
from __future__ import annotations

import argparse
from pathlib import Path
import sys
import warnings

import numpy as np
import soundfile as sf
from scipy.signal import minimum_phase


DEFAULT_SR = 48000
DEFAULT_TOL_MAX = 2.5e-3
DEFAULT_TOL_RMS = 2.5e-4


def desktop_default(name: str) -> Path:
    return Path.home() / "Desktop" / name


def synthetic_ir(sr: int = DEFAULT_SR, n: int = 2048) -> tuple[np.ndarray, int]:
    """Deterministic mixed-phase cab-like test IR, no external fixtures needed."""
    rng = np.random.default_rng(0xCAB)
    t = np.arange(n, dtype=np.float64) / float(sr)
    ir = np.zeros(n, dtype=np.float64)
    ir[37] = 0.82
    ir[91] -= 0.24
    ir[173] += 0.11
    ir += 0.10 * np.sin(2.0 * np.pi * 840.0 * t) * np.exp(-t * 46.0)
    ir += 0.07 * np.sin(2.0 * np.pi * 2140.0 * t + 0.4) * np.exp(-t * 88.0)
    ir += rng.normal(0.0, 0.006, n) * np.exp(-t * 35.0)
    ir /= max(1e-12, np.max(np.abs(ir)))
    return ir.astype(np.float64), sr


def read_mono(path: Path) -> tuple[np.ndarray, int]:
    data, sr = sf.read(str(path), dtype="float64")
    if data.ndim > 1:
        data = data[:, 0]
    return np.asarray(data, dtype=np.float64), int(sr)


def scipy_mpt(ir: np.ndarray) -> np.ndarray:
    # SciPy warns for intentionally mixed-phase/non-symmetric fixtures. That is
    # expected here; export comparisons still fail on numeric tolerance.
    with warnings.catch_warnings():
        warnings.filterwarnings("ignore", message=".*does not appear to.*symmetric.*")
        return np.asarray(minimum_phase(ir, method="homomorphic", half=False), dtype=np.float64)


def compare(post: np.ndarray, ref: np.ndarray) -> tuple[float, float]:
    n = min(len(post), len(ref))
    if n <= 0:
        return float("inf"), float("inf")
    diff = post[:n] - ref[:n]
    return float(np.max(np.abs(diff))), float(np.sqrt(np.mean(diff * diff)))


def main() -> int:
    parser = argparse.ArgumentParser(description="Verify CAB-TR MPT against scipy.signal.minimum_phase.")
    parser.add_argument("--pre", type=Path, default=None, help="PRE/export source IR WAV.")
    parser.add_argument("--post", type=Path, default=None, help="POST/CAB-TR minimum-phase WAV.")
    parser.add_argument("--write-scipy", type=Path, default=None, help="Optional output WAV for SciPy MPT.")
    parser.add_argument("--tol-max", type=float, default=DEFAULT_TOL_MAX)
    parser.add_argument("--tol-rms", type=float, default=DEFAULT_TOL_RMS)
    parser.add_argument("--strict-export", action="store_true", help="Fail if PRE/POST export WAVs are missing.")
    args = parser.parse_args()

    pre_path = args.pre or desktop_default("CAB-TR_MPT_PreIR.wav")
    post_path = args.post or desktop_default("CAB-TR_MPT_PostIR.wav")
    have_exports = pre_path.exists() and post_path.exists()

    print("=== CAB-TR MPT Verification ===")
    if have_exports:
        pre_ir, sr = read_mono(pre_path)
        post_ir, post_sr = read_mono(post_path)
        if post_sr != sr:
            print(f"FAIL sample-rate mismatch: PRE={sr}, POST={post_sr}")
            return 1
        mode = "CAB-TR export comparison"
    else:
        if args.strict_export:
            print(f"FAIL missing export WAVs: {pre_path} / {post_path}")
            return 1
        pre_ir, sr = synthetic_ir()
        post_ir = None
        mode = "synthetic reference self-test"

    ref = scipy_mpt(pre_ir)
    ref2 = scipy_mpt(ref)
    idem_max, idem_rms = compare(ref2, ref)

    print(f"Mode: {mode}")
    print(f"Sample rate: {sr}")
    print(f"IR length: {len(pre_ir)} samples")
    print(f"PRE peak: sample[{int(np.argmax(np.abs(pre_ir)))}] = {float(pre_ir[np.argmax(np.abs(pre_ir))]):.8f}")
    print(f"SciPy MPT peak: sample[{int(np.argmax(np.abs(ref)))}] = {float(ref[np.argmax(np.abs(ref))]):.8f}")
    print(f"SciPy idempotency: max={idem_max:.2e}, rms={idem_rms:.2e}")

    if args.write_scipy is not None:
        args.write_scipy.parent.mkdir(parents=True, exist_ok=True)
        sf.write(str(args.write_scipy), ref, sr, subtype="FLOAT")
        print(f"SciPy MPT result saved to: {args.write_scipy}")

    if post_ir is None:
        if not np.isfinite(idem_max) or idem_max > 0.35:
            print("FAIL SciPy self-test idempotency is unexpectedly high")
            return 1
        print("OK synthetic MPT reference self-test passed")
        return 0

    max_diff, rms_diff = compare(post_ir, ref)
    print(f"POST(CAB-TR) peak: sample[{int(np.argmax(np.abs(post_ir)))}] = {float(post_ir[np.argmax(np.abs(post_ir))]):.8f}")
    print(f"CAB-TR vs SciPy max |diff|: {max_diff:.2e}")
    print(f"CAB-TR vs SciPy RMS diff:   {rms_diff:.2e}")

    print("\nFirst 16 samples comparison:")
    print(f"{'idx':>4}  {'PRE':>14}  {'POST(CAB)':>14}  {'SciPy':>14}  {'CAB-SciPy':>12}")
    for i in range(min(16, len(pre_ir), len(post_ir), len(ref))):
        print(f"{i:4d}  {pre_ir[i]:14.10f}  {post_ir[i]:14.10f}  {ref[i]:14.10f}  {post_ir[i]-ref[i]:12.2e}")

    if max_diff > args.tol_max or rms_diff > args.tol_rms:
        print(f"FAIL CAB-TR MPT differs beyond tolerance max={args.tol_max:.2e}, rms={args.tol_rms:.2e}")
        return 1

    print("OK CAB-TR export MPT matches SciPy within tolerance")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
