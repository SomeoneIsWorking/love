-- love.video


--------------------------------------------------------------------------------
--------------------------------------------------------------------------------
----------------------------------OBJECTS---------------------------------------
--------------------------------------------------------------------------------
--------------------------------------------------------------------------------


-- VideoStream (love.thread.newVideoStream)
love.test.video.VideoStream = function(test)

  -- create obj
  local video = love.video.newVideoStream('resources/sample.ogv')
  test:assertObject(video)

  -- check def properties
  test:assertEquals('resources/sample.ogv', video:getFilename(), 'check filename')
  test:assertFalse(video:isPlaying(), 'check not playing by def')

  -- check playing and pausing states
  video:play()
  test:assertTrue(video:isPlaying(), 'check now playing')
  video:seek(0.3)
  test:assertRange(video:tell(), 0.3, 0.4, 'check seek/tell')
  video:rewind()
  test:assertRange(video:tell(), 0, 0.1, 'check rewind')
  video:pause()
  test:assertFalse(video:isPlaying(), 'check paused')

end


--------------------------------------------------------------------------------
--------------------------------------------------------------------------------
----------------------------------METHODS---------------------------------------
--------------------------------------------------------------------------------
--------------------------------------------------------------------------------


-- love.video.newVideoStream
-- @NOTE this is just basic nil checking, objs have their own test method
love.test.video.newVideoStream = function(test)
  test:assertObject(love.video.newVideoStream('resources/sample.ogv'))
end


-- love.video.newRecorder
-- @NOTE the last seconds of pictures and sound come back, and are saved as a
-- file of their own
love.test.video.newRecorder = function(test)
  local recorder = love.video.newRecorder({ seconds = 2, rate = 10, samplerate = 8000, channels = 1 })
  test:assertObject(recorder)
  test:assertFalse(recorder:hold(), 'check empty at first')
  test:assertEquals(nil, recorder:getImage(0), 'check no picture')
  local sound = love.sound.newSoundData(800, 8000, 16, 1)
  for index = 0, 799 do sound:setSample(index, 0.5) end
  for index = 0, 29 do
    local image = love.image.newImageData(32, 16)
    image:mapPixel(function() return index < 20 and 1 or 0, 0, index < 20 and 0 or 1, 1 end)
    -- waits for the picture before to be done
    recorder:hold()
    test:assertTrue(recorder:isDue(index * 0.101), 'check due')
    test:assertTrue(recorder:addImage(image, index * 0.101), 'check taken')
    recorder:addSound(sound)
  end
  test:assertTrue(recorder:hold(), 'check something kept')
  test:assertRange(recorder:getDuration(), 1.9, 2.1, 'check only the last seconds')
  local first = love.image.newImageData(recorder:getImage(0))
  local last = love.image.newImageData(recorder:getImage(2))
  test:assertEquals(32, first:getWidth(), 'check picture size')
  test:assertRange(first:getPixel(8, 8), 0.9, 1, 'check first picture red')
  test:assertRange(last:getPixel(8, 8), 0, 0.1, 'check last picture not red')
  test:assertRange(recorder:getSound():getSample(4000), 0.49, 0.51, 'check sound')
  love.filesystem.write('recorder.avi', '')
  recorder:save(love.filesystem.getSaveDirectory() .. '/recorder.avi')
  test:assertEquals('RIFF', love.filesystem.read('recorder.avi', 4), 'check file')
  love.filesystem.remove('recorder.avi')
  recorder:clear()
  test:assertFalse(recorder:hold(), 'check cleared')
end
