const fs = require('fs');
const path = require('path');
const archiver = require('archiver');

function createPackage() {
    return new Promise((resolve, reject) => {
        console.log('Packaging Amazon Q Extension...');
        
        // Create package name
        const packageName = 'amazon-q-extension.zip';
        const output = fs.createWriteStream(packageName);
        const archive = archiver('zip', { zlib: { level: 9 } });

        output.on('close', () => {
            console.log(`\n🎉 Package created: ${packageName}`);
            console.log(`📦 Package size: ${(archive.pointer() / 1024 / 1024).toFixed(2)} MB`);
            console.log('\nPackage contents:');
            console.log('- extension.json (manifest)');
            console.log('- src/extension.js (main code)');
            console.log('- package.json (dependencies)');
            console.log('- README.md (documentation)');
            console.log('- assets/ (icons and resources)');
            resolve();
        });

        archive.on('error', (err) => {
            reject(err);
        });

        archive.pipe(output);

        // Add dist folder contents
        if (fs.existsSync('dist')) {
            archive.directory('dist/', false);
            console.log('✓ Added dist/ folder to package');
        } else {
            console.log('⚠ dist/ folder not found. Run npm run build first.');
            reject(new Error('dist/ folder not found'));
            return;
        }

        archive.finalize();
    });
}

// Run packaging
createPackage().catch(console.error);
