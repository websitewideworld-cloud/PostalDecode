import 'dart:io';
import 'dart:isolate';
import 'dart:typed_data';

import 'package:camera/camera.dart';
import 'package:flutter/material.dart';
import 'package:image_picker/image_picker.dart';

import 'src/image_prep.dart';
import 'src/postaldecode_ffi.dart';

void main() {
  WidgetsFlutterBinding.ensureInitialized();
  runApp(const PostalDecodeTestApp());
}

Future<DecodedBarcodeOutput> _runCameraDecode(
  Uint8List pixels,
  int width,
  int height,
  int stride, {
  int rotationHintDeg = 0,
  int pixelStride = 1,
}) {
  return Isolate.run(() {
    final bindings = PostalDecodeBindings.open();
    return bindings.decodeGrayscale(
      pixels: pixels,
      width: width,
      height: height,
      stride: stride,
      rotationHintDeg: rotationHintDeg,
      maxResults: 1,
      scanMode: PostalScanMode.fast,
      pixelStride: pixelStride,
    );
  });
}

Future<(int, int, DecodedBarcodeOutput)> _decodeInBackground(Uint8List rawBytes) {
  return Isolate.run(() {
    final prep = prepareGrayscaleImage(rawBytes);
    final bindings = PostalDecodeBindings.open();
    final output = bindings.decodeGrayscale(
      pixels: prep.pixels,
      width: prep.width,
      height: prep.height,
      stride: prep.stride,
      maxResults: 1,
      scanMode: PostalScanMode.robust,
    );
    return (prep.width, prep.height, output);
  });
}

class PostalDecodeTestApp extends StatelessWidget {
  const PostalDecodeTestApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'PostalDecode Scanner',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        colorSchemeSeed: Colors.indigo,
        useMaterial3: true,
      ),
      home: const PostalScannerPage(),
    );
  }
}

enum _ScannerState {
  initializing,
  permissionDenied,
  permissionPermanentlyDenied,
  cameraUnavailable,
  scanning,
  galleryDecoding,
  result,
}

class PostalScannerPage extends StatefulWidget {
  const PostalScannerPage({super.key});

  @override
  State<PostalScannerPage> createState() => _PostalScannerPageState();
}

class _PostalScannerPageState extends State<PostalScannerPage>
    with WidgetsBindingObserver {
  final ImagePicker _picker = ImagePicker();

  CameraController? _cameraController;
  _ScannerState _state = _ScannerState.initializing;
  String? _errorMessage;

  bool _isProcessingFrame = false;
  DateTime _lastScanTime = DateTime.fromMillisecondsSinceEpoch(0);
  static const Duration _scanInterval = Duration(milliseconds: 400);

  DecodedBarcodeOutput? _result;
  File? _galleryImageFile;
  int? _imageWidth;
  int? _imageHeight;
  int? _elapsedMs;

  @override
  void initState() {
    super.initState();
    WidgetsBinding.instance.addObserver(this);
    _initCameraFlow();
  }

  @override
  void dispose() {
    WidgetsBinding.instance.removeObserver(this);
    _disposeCamera();
    super.dispose();
  }

  @override
  void didChangeAppLifecycleState(AppLifecycleState state) {
    if (state == AppLifecycleState.inactive || state == AppLifecycleState.paused) {
      _disposeCamera();
    } else if (state == AppLifecycleState.resumed) {
      if (_state == _ScannerState.scanning || _state == _ScannerState.initializing) {
        _initCameraFlow();
      }
    }
  }

  Future<void> _disposeCamera() async {
    final ctrl = _cameraController;
    _cameraController = null;
    if (ctrl != null) {
      try {
        if (ctrl.value.isStreamingImages) {
          await ctrl.stopImageStream();
        }
      } catch (_) {}
      try {
        await ctrl.dispose();
      } catch (_) {}
    }
  }

  Future<void> _initCameraFlow() async {
    if (!mounted) return;
    setState(() {
      _state = _ScannerState.initializing;
      _errorMessage = null;
    });

    try {
      final cameras = await availableCameras();
      if (!mounted || _state != _ScannerState.initializing) return;
      if (cameras.isEmpty) {
        setState(() {
          _state = _ScannerState.cameraUnavailable;
          _errorMessage = 'No cameras found on this device.';
        });
        return;
      }

      final rear = cameras.firstWhere(
        (c) => c.lensDirection == CameraLensDirection.back,
        orElse: () => cameras.first,
      );

      await _disposeCamera();
      final ctrl = CameraController(
        rear,
        ResolutionPreset.high,
        enableAudio: false,
        imageFormatGroup: ImageFormatGroup.yuv420,
      );
      _cameraController = ctrl;

      await ctrl.initialize();
      if (!mounted || _state != _ScannerState.initializing) return;

      await ctrl.startImageStream(_onCameraFrame);
      if (!mounted || _state != _ScannerState.initializing) return;

      setState(() {
        _state = _ScannerState.scanning;
      });
    } on CameraException catch (e) {
      if (!mounted) return;
      if (e.code == 'CameraAccessDenied' || e.code == 'CameraAccessDeniedWithoutPrompt') {
        setState(() => _state = _ScannerState.permissionDenied);
      } else {
        setState(() {
          _state = _ScannerState.cameraUnavailable;
          _errorMessage = 'Camera error (${e.code}): ${e.description}';
        });
      }
    } catch (e) {
      if (!mounted) return;
      setState(() {
        _state = _ScannerState.cameraUnavailable;
        _errorMessage = 'Camera initialization failed: $e';
      });
    }
  }

  void _onCameraFrame(CameraImage image) {
    if (_state != _ScannerState.scanning || _isProcessingFrame) return;
    final now = DateTime.now();
    if (now.difference(_lastScanTime) < _scanInterval) return;

    if (image.planes.isEmpty) return;
    _isProcessingFrame = true;
    _lastScanTime = now;

    // Plane 0 of YUV420 is 8-bit grayscale luminance.
    final plane = image.planes[0];
    final width = image.width;
    final height = image.height;
    final stride = plane.bytesPerRow;
    final pixelStride = plane.bytesPerPixel ?? 1;
    final sensorRotation = _cameraController?.description.sensorOrientation ?? 0;
    final bytes = Uint8List.fromList(plane.bytes);

    final sw = Stopwatch()..start();
    _runCameraDecode(
      bytes,
      width,
      height,
      stride,
      rotationHintDeg: sensorRotation,
      pixelStride: pixelStride,
    )
        .then((output) async {
      sw.stop();
      if (!mounted) return;
      if (output.isSuccess && _state == _ScannerState.scanning) {
        await _disposeCamera();
        if (!mounted) return;
        setState(() {
          _result = output;
          _galleryImageFile = null;
          _imageWidth = width;
          _imageHeight = height;
          _elapsedMs = sw.elapsedMilliseconds;
          _state = _ScannerState.result;
        });
      } else if (output.status != PostalStatus.errNotFound) {
        debugPrint('Camera decode non-OK status: ${PostalStatus.describe(output.status)}');
      }
    }).catchError((Object e) {
      debugPrint('Camera decode error: $e');
    }).whenComplete(() {
      _isProcessingFrame = false;
    });
  }

  static DecodedBarcodeOutput _decodeGrayIsolate(
    Uint8List pixels,
    int width,
    int height,
    int stride,
  ) {
    final bindings = PostalDecodeBindings.open();
    return bindings.decodeGrayscale(
      pixels: pixels,
      width: width,
      height: height,
      stride: stride,
    );
  }

  Future<void> _pickFromGallery() async {
    await _disposeCamera();
    if (!mounted) return;
    setState(() {
      _state = _ScannerState.galleryDecoding;
    });
    try {
      final picked = await _picker.pickImage(source: ImageSource.gallery);
      if (picked == null) {
        // Cancelled: return to live scanning
        await _initCameraFlow();
        return;
      }

      final file = File(picked.path);
      final sw = Stopwatch()..start();
      final rawBytes = await file.readAsBytes();
      final decodedTuple = await _decodeInBackground(rawBytes);
      sw.stop();

      if (!mounted) return;
      setState(() {
        _galleryImageFile = file;
        _imageWidth = decodedTuple.$1;
        _imageHeight = decodedTuple.$2;
        _result = decodedTuple.$3;
        _elapsedMs = sw.elapsedMilliseconds;
        _state = _ScannerState.result;
      });
    } catch (e) {
      if (!mounted) return;
      setState(() {
        _galleryImageFile = null;
        _result = DecodedBarcodeOutput(
          status: PostalStatus.errInternal,
          libraryVersion: 'v1.0.0',
          errorMessage: 'Gallery decode error: $e',
        );
        _state = _ScannerState.result;
      });
    }
  }

  static (int, int, DecodedBarcodeOutput) _prepareAndDecodeImage(Uint8List rawBytes) {
    final prep = prepareGrayscaleImage(rawBytes);
    final bindings = PostalDecodeBindings.open();
    final output = bindings.decodeGrayscale(
      pixels: prep.pixels,
      width: prep.width,
      height: prep.height,
      stride: prep.stride,
    );
    return (prep.width, prep.height, output);
  }

  Future<void> _scanAgain() async {
    setState(() {
      _result = null;
      _galleryImageFile = null;
      _imageWidth = null;
      _imageHeight = null;
      _elapsedMs = null;
    });
    await _initCameraFlow();
  }

  @override
  Widget build(BuildContext context) {
    switch (_state) {
      case _ScannerState.initializing:
        return const Scaffold(
          body: Center(
            child: Column(
              mainAxisSize: MainAxisSize.min,
              children: [
                CircularProgressIndicator(),
                SizedBox(height: 16),
                Text('Starting PostalDecode Camera...'),
              ],
            ),
          ),
        );
      case _ScannerState.permissionDenied:
      case _ScannerState.permissionPermanentlyDenied:
        return _buildPermissionView();
      case _ScannerState.cameraUnavailable:
        return _buildCameraErrorView();
      case _ScannerState.scanning:
        return _buildScannerView();
      case _ScannerState.galleryDecoding:
        return const Scaffold(
          body: Center(
            child: Column(
              mainAxisSize: MainAxisSize.min,
              children: [
                CircularProgressIndicator(),
                SizedBox(height: 16),
                Text('Decoding selected image...'),
              ],
            ),
          ),
        );
      case _ScannerState.result:
        return _buildResultView();
    }
  }

  Widget _buildPermissionView() {
    final permanent = _state == _ScannerState.permissionPermanentlyDenied;
    return Scaffold(
      appBar: AppBar(title: const Text('PostalDecode v1.0.0')),
      body: Center(
        child: Padding(
          padding: const EdgeInsets.all(24),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              const Icon(Icons.camera_alt_outlined, size: 64),
              const SizedBox(height: 16),
              Text(
                permanent
                    ? 'Camera permission is permanently denied. Enable Camera access in Android Settings.'
                    : 'Camera permission is required for live postal barcode scanning.',
                textAlign: TextAlign.center,
              ),
              const SizedBox(height: 20),
              FilledButton(
                onPressed: _initCameraFlow,
                child: const Text('Grant Camera Permission'),
              ),
              const SizedBox(height: 12),
              OutlinedButton.icon(
                onPressed: _pickFromGallery,
                icon: const Icon(Icons.photo_library),
                label: const Text('Choose from Gallery'),
              ),
            ],
          ),
        ),
      ),
    );
  }

  Widget _buildCameraErrorView() {
    return Scaffold(
      appBar: AppBar(title: const Text('PostalDecode v1.0.0')),
      body: Center(
        child: Padding(
          padding: const EdgeInsets.all(24),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              const Icon(Icons.videocam_off_outlined, size: 64),
              const SizedBox(height: 16),
              Text(_errorMessage ?? 'Camera unavailable', textAlign: TextAlign.center),
              const SizedBox(height: 20),
              FilledButton(onPressed: _initCameraFlow, child: const Text('Retry')),
              const SizedBox(height: 12),
              OutlinedButton.icon(
                onPressed: _pickFromGallery,
                icon: const Icon(Icons.photo_library),
                label: const Text('Choose from Gallery'),
              ),
            ],
          ),
        ),
      ),
    );
  }

  Widget _buildScannerView() {
    final ctrl = _cameraController;
    return Scaffold(
      backgroundColor: Colors.black,
      body: Stack(
        fit: StackFit.expand,
        children: [
          if (ctrl != null && ctrl.value.isInitialized)
            Center(child: CameraPreview(ctrl)),
          // Centered scanning frame guide
          Center(
            child: LayoutBuilder(
              builder: (context, constraints) {
                final frameW = constraints.maxWidth * 0.85;
                final frameH = 140.0;
                return Column(
                  mainAxisSize: MainAxisSize.min,
                  children: [
                    Container(
                      width: frameW,
                      height: frameH,
                      decoration: BoxDecoration(
                        border: Border.all(color: Colors.greenAccent, width: 3),
                        borderRadius: BorderRadius.circular(12),
                      ),
                    ),
                    const SizedBox(height: 12),
                    Container(
                      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
                      decoration: BoxDecoration(
                        color: Colors.black54,
                        borderRadius: BorderRadius.circular(8),
                      ),
                      child: const Text(
                        'Align postal barcode inside the frame',
                        style: TextStyle(color: Colors.white, fontSize: 13),
                      ),
                    ),
                  ],
                );
              },
            ),
          ),
          // Top status bar
          SafeArea(
            child: Align(
              alignment: Alignment.topCenter,
              child: Padding(
                padding: const EdgeInsets.all(12),
                child: Chip(
                  backgroundColor: Colors.black54,
                  label: const Text(
                    'PostalDecode v1.0.0 • Scanning...',
                    style: TextStyle(color: Colors.white),
                  ),
                ),
              ),
            ),
          ),
          // Bottom Gallery button
          SafeArea(
            child: Align(
              alignment: Alignment.bottomCenter,
              child: Padding(
                padding: const EdgeInsets.only(bottom: 24),
                child: FilledButton.icon(
                  onPressed: _pickFromGallery,
                  icon: const Icon(Icons.photo_library),
                  label: const Text('Gallery'),
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildResultView() {
    final cs = Theme.of(context).colorScheme;
    final res = _result;
    final ok = res != null && res.isSuccess;

    return Scaffold(
      appBar: AppBar(title: const Text('PostalDecode v1.0.0 — Result')),
      body: SingleChildScrollView(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            if (_galleryImageFile != null)
              Container(
                height: 200,
                margin: const EdgeInsets.only(bottom: 16),
                decoration: BoxDecoration(
                  color: cs.surfaceContainerHighest,
                  borderRadius: BorderRadius.circular(12),
                ),
                clipBehavior: Clip.antiAlias,
                child: Image.file(_galleryImageFile!, fit: BoxFit.contain),
              ),
            Card(
              color: ok ? cs.secondaryContainer : cs.errorContainer,
              child: Padding(
                padding: const EdgeInsets.all(16),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text(
                      ok ? 'Barcode Decoded' : 'No supported postal barcode found',
                      style: Theme.of(context).textTheme.titleMedium?.copyWith(
                            fontWeight: FontWeight.bold,
                          ),
                    ),
                    const Divider(),
                    if (res != null) ...[
                      _row('Status', PostalStatus.describe(res.status)),
                      if (ok) ...[
                        _row('Format', PostalFormat.displayName(res.format)),
                        _row('Payload', res.payload),
                        _row('Check Digit', res.checkDigitValid ? 'Valid' : 'N/A or Invalid'),
                        _row('Orientation', '${res.orientationDeg}°'),
                      ],
                      if (_imageWidth != null && _imageHeight != null)
                        _row('Dimensions', '${_imageWidth}x$_imageHeight'),
                      if (_elapsedMs != null) _row('Processing Time', '$_elapsedMs ms'),
                      _row('Native Version', res.libraryVersion),
                    ],
                  ],
                ),
              ),
            ),
            const SizedBox(height: 20),
            FilledButton.icon(
              onPressed: _scanAgain,
              icon: const Icon(Icons.qr_code_scanner),
              label: const Text('Scan Again'),
            ),
            const SizedBox(height: 12),
            OutlinedButton.icon(
              onPressed: _pickFromGallery,
              icon: const Icon(Icons.photo_library),
              label: const Text('Gallery'),
            ),
          ],
        ),
      ),
    );
  }

  Widget _row(String label, String value) {
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 2),
      child: Row(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          SizedBox(
            width: 120,
            child: Text('$label:', style: const TextStyle(fontWeight: FontWeight.w600)),
          ),
          Expanded(child: SelectableText(value)),
        ],
      ),
    );
  }
}
